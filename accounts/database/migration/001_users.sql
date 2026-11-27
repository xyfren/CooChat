CREATE EXTENSION IF NOT EXISTS pg_trgm;

CREATE TABLE public.users (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    username VARCHAR(31) NOT NULL,
    display_name TEXT NOT NULL CHECK (btrim(display_name) <> ''),
    bio TEXT,
    avatar_url TEXT,
    is_active BOOLEAN NOT NULL DEFAULT TRUE,
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT users_username_format
        CHECK (username COLLATE "C" ~ '^[A-Za-z][A-Za-z0-9_]{4,30}$')
);

CREATE UNIQUE INDEX users_username_unique ON public.users (lower(username COLLATE "C"));

CREATE INDEX users_username_trgm_idx
    ON public.users USING GIN (username COLLATE "C" gin_trgm_ops)
    WHERE is_active;
