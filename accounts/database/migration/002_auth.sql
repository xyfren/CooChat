CREATE TABLE public.credentials (
    user_id BIGINT PRIMARY KEY REFERENCES public.users (id) ON DELETE CASCADE,
    password_hash TEXT NOT NULL CHECK (password_hash <> '')
);

CREATE TABLE public.sessions (
    token_hash BYTEA PRIMARY KEY CHECK (octet_length(token_hash) = 32),
    user_id BIGINT NOT NULL REFERENCES public.users (id) ON DELETE CASCADE,
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    expires_at TIMESTAMPTZ NOT NULL CHECK (expires_at > created_at)
);

CREATE INDEX sessions_by_user ON public.sessions (user_id);
CREATE INDEX sessions_by_expiry ON public.sessions (expires_at);
