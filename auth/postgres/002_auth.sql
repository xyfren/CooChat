CREATE TABLE public.auth_credentials (
    user_id BIGINT PRIMARY KEY REFERENCES public.users (id) ON DELETE CASCADE,
    email TEXT NOT NULL CHECK (email <> '' AND email = btrim(email)),
    password_hash TEXT NOT NULL CHECK (password_hash <> '')
);

CREATE UNIQUE INDEX auth_credentials_email_unique
    ON public.auth_credentials (lower(email));

CREATE TABLE public.auth_sessions (
    token_hash BYTEA PRIMARY KEY CHECK (octet_length(token_hash) = 32),
    user_id BIGINT NOT NULL REFERENCES public.users (id) ON DELETE CASCADE,
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    expires_at TIMESTAMPTZ NOT NULL CHECK (expires_at > created_at)
);

CREATE INDEX auth_sessions_by_user ON public.auth_sessions (user_id);
CREATE INDEX auth_sessions_by_expiry ON public.auth_sessions (expires_at);
