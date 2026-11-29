ALTER TABLE public.messages
    ADD COLUMN has_sensitive_data BOOLEAN NOT NULL DEFAULT FALSE;
