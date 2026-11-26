DO $$
DECLARE
    table_to_drop record;
    type_to_drop record;
BEGIN
    FOR table_to_drop IN
        SELECT ns.nspname AS schema_name, rel.relname AS table_name, rel.relkind
        FROM pg_catalog.pg_class AS rel
        JOIN pg_catalog.pg_namespace AS ns ON ns.oid = rel.relnamespace
        WHERE rel.relkind IN ('r', 'p', 'f')
          AND ns.nspname <> 'information_schema'
          AND left(ns.nspname, 3) <> 'pg_'
    LOOP
        IF table_to_drop.relkind = 'f' THEN
            EXECUTE format('DROP FOREIGN TABLE IF EXISTS %I.%I CASCADE',
                           table_to_drop.schema_name, table_to_drop.table_name);
        ELSE
            EXECUTE format('DROP TABLE IF EXISTS %I.%I CASCADE',
                           table_to_drop.schema_name, table_to_drop.table_name);
        END IF;
    END LOOP;

    FOR type_to_drop IN
        SELECT ns.nspname AS schema_name, typ.typname AS type_name
        FROM pg_catalog.pg_type AS typ
        JOIN pg_catalog.pg_namespace AS ns ON ns.oid = typ.typnamespace
        WHERE typ.typtype = 'e'
          AND ns.nspname <> 'information_schema'
          AND left(ns.nspname, 3) <> 'pg_'
    LOOP
        EXECUTE format('DROP TYPE IF EXISTS %I.%I CASCADE',
                       type_to_drop.schema_name, type_to_drop.type_name);
    END LOOP;
END;
$$;
