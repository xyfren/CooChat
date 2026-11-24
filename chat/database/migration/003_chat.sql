CREATE TYPE public.chat_type AS ENUM ('direct', 'group');
CREATE TYPE public.chat_member_role AS ENUM ('owner', 'admin', 'member');

CREATE TABLE public.chats (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    type public.chat_type NOT NULL,
    name VARCHAR(255),
    description TEXT,
    avatar_url TEXT,
    created_by BIGINT NOT NULL REFERENCES public.users (id),
    direct_user_low_id BIGINT REFERENCES public.users (id),
    direct_user_high_id BIGINT REFERENCES public.users (id),
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,

    CONSTRAINT chats_direct_pair_unique UNIQUE (direct_user_low_id, direct_user_high_id),
    CONSTRAINT chats_type_fields CHECK (
        (
            type = 'direct'
            AND direct_user_low_id IS NOT NULL
            AND direct_user_high_id IS NOT NULL
            AND direct_user_low_id < direct_user_high_id
            AND created_by IN (direct_user_low_id, direct_user_high_id)
            AND name IS NULL
            AND description IS NULL
            AND avatar_url IS NULL
        ) OR (
            type = 'group'
            AND direct_user_low_id IS NULL
            AND direct_user_high_id IS NULL
            AND name IS NOT NULL
            AND btrim(name) <> ''
        )
    )
);

CREATE TABLE public.members (
    chat_id BIGINT NOT NULL REFERENCES public.chats (id) ON DELETE CASCADE,
    user_id BIGINT NOT NULL REFERENCES public.users (id),
    role public.chat_member_role NOT NULL DEFAULT 'member',
    joined_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (chat_id, user_id)
);

CREATE INDEX members_by_user ON public.members (user_id, chat_id);

CREATE TABLE public.messages (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    chat_id BIGINT NOT NULL REFERENCES public.chats (id) ON DELETE CASCADE,
    sender_id BIGINT NOT NULL REFERENCES public.users (id),
    body TEXT NOT NULL CHECK (btrim(body, E' \t\r\n') <> ''),
    reply_to_message_id BIGINT,
    forwarded_from_sender_id BIGINT REFERENCES public.users (id),
    forwarded_from_message_id BIGINT REFERENCES public.messages (id) ON DELETE SET NULL,
    idempotency_key BIGINT NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
    edited_at TIMESTAMPTZ,
    deleted_at TIMESTAMPTZ,

    CONSTRAINT messages_sender_retry_unique UNIQUE (sender_id, idempotency_key),
    -- Этот UNIQUE заодно создаёт индекс по chat_id и id для истории чата
    CONSTRAINT messages_chat_and_id_unique UNIQUE (chat_id, id),
    CONSTRAINT messages_reply_in_same_chat
        FOREIGN KEY (chat_id, reply_to_message_id) REFERENCES public.messages (chat_id, id)
        ON DELETE SET NULL (reply_to_message_id),
    CONSTRAINT messages_forward_has_sender
        CHECK (forwarded_from_message_id IS NULL OR forwarded_from_sender_id IS NOT NULL),
    CONSTRAINT messages_reply_or_forward
        CHECK (reply_to_message_id IS NULL OR forwarded_from_sender_id IS NULL)
);

CREATE INDEX messages_by_reply
    ON public.messages (chat_id, reply_to_message_id)
    WHERE reply_to_message_id IS NOT NULL;

CREATE INDEX messages_by_forwarded_source
    ON public.messages (forwarded_from_message_id)
    WHERE forwarded_from_message_id IS NOT NULL;
