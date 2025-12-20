import pytest
import pathlib
import sys
import json
import os

os.environ['TESTSUITE_POSTGRESQL_URI'] = 'postgresql://cake_user:cake_password@localhost:5432/cake_db'

from testsuite.databases.pgsql import discover

pytest_plugins = [
    'testsuite.pytest_plugin',
    'testsuite.databases.pgsql.pytest_plugin',
]

@pytest.fixture(scope='session')
def root_dir():
    return pathlib.Path(__file__).parent.parent

@pytest.fixture(scope='session')
def service_source_dir(root_dir):
    return root_dir

@pytest.fixture(scope='session')
def build_dir(root_dir):
    return root_dir / 'build' 

@pytest.fixture(scope='session')
def pgsql_local(service_source_dir, pgsql_local_create):
    schema_path = service_source_dir / 'sql/schemas'
    if not schema_path.exists() or not any(schema_path.iterdir()):
        raise RuntimeError(f"Schemas dir empty or missing: {schema_path}")

    databases = discover.find_schemas(
        'cake_db',
        [schema_path]
    )
    return pgsql_local_create(list(databases.values()))

@pytest.fixture(scope='session')
def service_port():
    return 8080

@pytest.fixture(scope='session')
def service_baseurl(service_port):
    return f'http://localhost:{service_port}/'

def _make_db_url(conn_info):
    return f'postgresql://cake_user:cake_password@localhost:{conn_info.port}/cake_db'

@pytest.fixture(scope='session')
async def service_daemon(
    create_daemon_scope, 
    service_baseurl, 
    root_dir, 
    build_dir,
    pgsql_local,
    tmp_path_factory, 
):
    bin_path = build_dir / 'src' / 'cake_service'
    
    config_path = root_dir / 'configs' / 'static_config.yaml'
    config_vars_path = root_dir / 'configs' / 'config_vars.yaml'

    if not bin_path.exists():
        raise RuntimeError(f"Binary not found at {bin_path}. Did you run 'make'?")

    try:
        conn_info = None
        if 'cake_db' in pgsql_local:
            conn_info = pgsql_local['cake_db']
        elif len(pgsql_local) > 0:
            first_db_key = next(iter(pgsql_local))
            conn_info = pgsql_local[first_db_key]
        
        if not conn_info:
             raise RuntimeError("No databases initialized!")

        db_url = _make_db_url(conn_info)

    except Exception as e:
        raise RuntimeError(f"Failed to get DB connection string: {e}")

    overrides_dir = tmp_path_factory.mktemp('overrides')
    overrides_path = overrides_dir / 'config_vars_overrides.yaml'
    
    overrides_data = {
        "dbconnection": db_url,
        "server-port": 8080
    }

    with open(overrides_path, 'w') as f:
        json.dump(overrides_data, f)

    async with create_daemon_scope(
        args=[
            str(bin_path),
            '--config', str(config_path),
            '--config_vars', str(config_vars_path),
            '--config_vars_override', str(overrides_path),
        ],
        ping_url=service_baseurl + 'ping',
    ) as scope:
        yield scope

@pytest.fixture
async def api_client(
    ensure_daemon_started, 
    service_daemon, 
    create_service_client, 
    service_baseurl
):
    await ensure_daemon_started(service_daemon)
    return create_service_client(service_baseurl)