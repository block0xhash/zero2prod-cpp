CREATE EXTENSION IF NOT EXISTS "pgcrypto";

CREATE TABLE subscriptions (
    id            uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    email         TEXT NOT NULL UNIQUE,
    name          TEXT NOT NULL,
    subscribed_at timestamptz NOT NULL DEFAULT now(),
    status        TEXT NOT NULL DEFAULT 'pending_confirmation'
);
