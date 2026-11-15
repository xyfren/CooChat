#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

modules=(accounts chat)
declare -A migrations=()
shopt -s nullglob

for module in "${modules[@]}"; do
    for file in "$module/database/migration"/[0-9]*.sql; do
        filename=${file##*/}
        if [[ ! $filename =~ ^0*([1-9][0-9]*)_[a-zA-Z0-9_-]+\.sql$ ]]; then
            printf 'Неправильное имя файла миграции — %s\n' "$file" >&2
            exit 1
        fi

        version=${BASH_REMATCH[1]}
        if [[ -v migrations[$version] ]]; then
            printf 'Версия миграции %s повторяется в %s и %s\n' \
                "$version" "${migrations[$version]}" "$file" >&2
            exit 1
        fi
        migrations[$version]=$file
    done
done

if (( ${#migrations[@]} == 0 )); then
    printf 'Миграций нет\n'
    exit 0
fi

versions=$(printf '%s\n' "${!migrations[@]}" | LC_ALL=C sort -n)

psql_cmd=(psql -X --set=ON_ERROR_STOP=1
    --host="${PGHOST:-127.0.0.1}" --port="${PGPORT:-5432}" \
    --username="${PGUSER:-coochat_app}" --dbname="${PGDATABASE:-coochat_db}")

applied_versions=$("${psql_cmd[@]}" --quiet --no-align --tuples-only \
    --command='CREATE TABLE IF NOT EXISTS public.schema_migrations (
        version INTEGER PRIMARY KEY,
        applied_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP
    )' \
    --command='SELECT version FROM public.schema_migrations')

pending=()
while IFS= read -r version; do
    if grep -Fxq "$version" <<< "$applied_versions"; then
        continue
    fi

    file=${migrations[$version]}
    printf 'Нужно применить миграцию %s\n' "$file"
    pending+=(--file="$file"
        --command="INSERT INTO public.schema_migrations (version) VALUES ($version)")
done <<< "$versions"

if (( ${#pending[@]} == 0 )); then
    printf 'Все миграции уже применены\n'
    exit 0
fi

"${psql_cmd[@]}" --single-transaction "${pending[@]}"
