#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

exec psql -X --set=ON_ERROR_STOP=1 --single-transaction \
    --host="${PGHOST:-127.0.0.1}" --port="${PGPORT:-5432}" \
    --username="${PGUSER:-coochat_app}" --dbname="${PGDATABASE:-coochat_db}" \
    --file="$script_dir/drop_tables.sql"
