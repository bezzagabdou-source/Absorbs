import { pool } from "@/db";

/**
 * Idempotent bootstrap: creates the tables/indexes if they don't exist yet, so a
 * fresh database works right after the first deploy — no `drizzle-kit push` needed.
 * Mirrors src/db/schema.ts (keep both in sync when you change the schema).
 */
const DDL = `
create schema if not exists barq;

create table if not exists barq.users (
  id text primary key,
  email text not null,
  display_name text,
  photo_url text,
  locale text not null default 'ar',
  plan text not null default 'free',
  plan_expires_at timestamptz,
  credits_used integer not null default 0,
  usage_day text,
  total_runs integer not null default 0,
  created_at timestamptz not null default now(),
  last_seen_at timestamptz not null default now()
);

create table if not exists barq.conversations (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  title text not null default '',
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists conv_user_idx on barq.conversations (user_id, updated_at);

create table if not exists barq.messages (
  id uuid primary key default gen_random_uuid(),
  conversation_id uuid not null references barq.conversations(id) on delete cascade,
  role text not null,
  content text not null,
  created_at timestamptz not null default now()
);
create index if not exists msg_conv_idx on barq.messages (conversation_id, created_at);

create table if not exists barq.tool_runs (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  tool text not null,
  title text not null default '',
  input text not null,
  output text not null,
  created_at timestamptz not null default now()
);
create index if not exists runs_user_idx on barq.tool_runs (user_id, created_at);

create table if not exists barq.orders (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  plan text not null default 'pro',
  period text not null default 'monthly',
  amount_dzd integer not null,
  status text not null default 'pending',
  provider text not null default 'chargily',
  provider_ref text,
  created_at timestamptz not null default now()
);
create index if not exists orders_user_idx on barq.orders (user_id);

alter table barq.users add column if not exists provider text not null default 'password';
alter table barq.users add column if not exists email_verified boolean not null default false;
alter table barq.users add column if not exists login_count integer not null default 0;
alter table barq.users add column if not exists pref_tier text not null default 'v6';
alter table barq.users add column if not exists last_login_at timestamptz;
alter table barq.users add column if not exists meter_used_ms bigint not null default 0;
alter table barq.users add column if not exists meter_reset_at timestamptz;
alter table barq.users add column if not exists meter_last_at timestamptz;
alter table barq.users add column if not exists trial_ends_at timestamptz;
update barq.users set trial_ends_at = now() + interval '7 days' where trial_ends_at is null;

create table if not exists barq.ai_memories (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  content text not null,
  source text not null default 'user',
  created_at timestamptz not null default now()
);
create index if not exists mem_user_idx on barq.ai_memories (user_id, created_at);

create table if not exists barq.projects (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  title text not null default '',
  html text not null,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists proj_user_idx on barq.projects (user_id, updated_at);

create table if not exists barq.login_events (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  kind text not null default 'login',
  provider text not null default 'password',
  user_agent text not null default '',
  created_at timestamptz not null default now()
);
create index if not exists login_user_idx on barq.login_events (user_id, created_at);

create table if not exists barq.push_subs (
  endpoint text primary key,
  p256dh text,
  auth text,
  user_id text,
  created_at timestamptz not null default now(),
  last_sent_at timestamptz
);

create table if not exists barq.game_saves (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  game text not null,
  slot text not null default 'auto',
  data jsonb not null,
  updated_at timestamptz not null default now()
);
create unique index if not exists game_saves_uq on barq.game_saves (user_id, game, slot);

create table if not exists barq.promo_codes (
  code text primary key,
  plan text not null default 'pro',
  days integer not null default 30,
  max_uses integer not null default 100,
  used integer not null default 0,
  active boolean not null default true,
  created_at timestamptz not null default now()
);

/* ── v17 SMITH + MASTERY ─────────────────────────────────────────────────────── */

create table if not exists barq.smith_games (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  slug text not null,
  title text not null default '',
  blueprint text not null,
  theme text not null default 'neon',
  engine text not null default 'smith',
  config jsonb not null default '{}'::jsonb,
  html text not null,
  visibility text not null default 'private',
  plays integer not null default 0,
  likes integer not null default 0,
  best_score integer not null default 0,
  bytes integer not null default 0,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create unique index if not exists smith_games_slug_uq on barq.smith_games (slug);
create index if not exists smith_games_user_idx on barq.smith_games (user_id, updated_at);
create index if not exists smith_games_public_idx on barq.smith_games (visibility, plays);

create table if not exists barq.smith_scores (
  id uuid primary key default gen_random_uuid(),
  game_id uuid not null references barq.smith_games(id) on delete cascade,
  user_id text not null references barq.users(id) on delete cascade,
  score integer not null default 0,
  level integer not null default 1,
  duration_ms integer not null default 0,
  handle text not null default '',
  created_at timestamptz not null default now()
);
create index if not exists smith_scores_board_idx on barq.smith_scores (game_id, score);
create index if not exists smith_scores_user_idx on barq.smith_scores (user_id, created_at);

create table if not exists barq.mastery_profiles (
  user_id text primary key references barq.users(id) on delete cascade,
  xp integer not null default 0,
  level integer not null default 1,
  games_built integer not null default 0,
  games_played integer not null default 0,
  runs_submitted integer not null default 0,
  mind_reads integer not null default 0,
  best_score integer not null default 0,
  streak integer not null default 0,
  longest_streak integer not null default 0,
  last_active_day text,
  badges jsonb not null default '[]'::jsonb,
  updated_at timestamptz not null default now()
);
create index if not exists mastery_xp_idx on barq.mastery_profiles (xp);

create table if not exists barq.mind_events (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  kind text not null default 'mind',
  intent text not null default '',
  lang text not null default '',
  confidence integer not null default 0,
  ms integer not null default 0,
  payload jsonb not null default '{}'::jsonb,
  created_at timestamptz not null default now()
);
create index if not exists mind_user_idx on barq.mind_events (user_id, created_at);
create index if not exists mind_kind_idx on barq.mind_events (kind, created_at);

/* ── v18 ATLAS: knowledge vault · file factory · preferences · voice log ───── */

create table if not exists barq.atlas_docs (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  name text not null default 'document',
  origin text not null default 'upload',
  source text,
  text text not null,
  bytes integer not null default 0,
  created_at timestamptz not null default now()
);
create index if not exists atlas_docs_user_idx on barq.atlas_docs (user_id, created_at);

create table if not exists barq.atlas_files (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  conversation_id uuid,
  title text not null default 'file',
  kind text not null default 'html',
  filename text not null default 'nexus-file',
  mime text not null default 'text/html',
  content text not null,
  bytes integer not null default 0,
  extras jsonb not null default '[]'::jsonb,
  visibility text not null default 'private',
  views integer not null default 0,
  downloads integer not null default 0,
  created_at timestamptz not null default now()
);
create index if not exists atlas_files_user_idx on barq.atlas_files (user_id, created_at);
create index if not exists atlas_files_conv_idx on barq.atlas_files (conversation_id);

create table if not exists barq.atlas_prefs (
  user_id text primary key references barq.users(id) on delete cascade,
  prefs jsonb not null default '{}'::jsonb,
  updated_at timestamptz not null default now()
);

create table if not exists barq.atlas_voice (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  voice text not null default 'Zephyr',
  persona text not null default 'friend',
  lang text not null default 'ar',
  turns integer not null default 0,
  duration_ms integer not null default 0,
  latency_ms integer not null default 0,
  engine text not null default 'gemini',
  created_at timestamptz not null default now()
);
create index if not exists atlas_voice_user_idx on barq.atlas_voice (user_id, created_at);

create table if not exists barq.atlas_sites (
  slug text primary key,
  user_id text not null references barq.users(id) on delete cascade,
  title text not null default 'Nexus Site',
  kind text not null default 'site',
  language text not null default 'ar',
  html text not null,
  files jsonb not null default '[]'::jsonb,
  bytes integer not null default 0,
  lines integer not null default 0,
  models jsonb not null default '[]'::jsonb,
  visibility text not null default 'public',
  views integer not null default 0,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists atlas_sites_user_idx on barq.atlas_sites (user_id, created_at);

create table if not exists barq.security_state (
  user_id text primary key references barq.users(id) on delete cascade,
  phone text,
  phone_verified boolean not null default false,
  code_hash text,
  code_expires_at timestamptz,
  code_sent_at timestamptz,
  code_attempts integer not null default 0,
  verified_at timestamptz,
  two_factor text not null default 'off',
  updated_at timestamptz not null default now()
);

create table if not exists barq.apex_projects (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  slug text not null,
  title text not null default '',
  tagline text not null default '',
  blueprint text not null,
  kind text not null default 'app',
  palette text not null default 'midnight',
  lang text not null default 'ar',
  scale text not null default 'large',
  plan jsonb not null default '{}'::jsonb,
  manifest jsonb not null default '[]'::jsonb,
  html text not null,
  modules integer not null default 0,
  lines integer not null default 0,
  files integer not null default 0,
  bytes integer not null default 0,
  score integer not null default 0,
  data_rows integer not null default 0,
  build_ms integer not null default 0,
  visibility text not null default 'private',
  views integer not null default 0,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create unique index if not exists apex_projects_slug_uq on barq.apex_projects (slug);
create index if not exists apex_projects_user_idx on barq.apex_projects (user_id, updated_at);
create index if not exists apex_projects_public_idx on barq.apex_projects (visibility, views);

/* ═══════════════════════════════════════════════════════════════════════
 * v20 · NEXUS ATELIER — runs + skills preferences + source documents
 * (keep in sync with src/db/schema.ts)
 * ═══════════════════════════════════════════════════════════════════════ */

create table if not exists barq.atelier_runs (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  goal text not null,
  mode text not null default 'auto',
  ok boolean not null default false,
  degraded boolean not null default false,
  steps integer not null default 0,
  model text not null default '',
  ms integer not null default 0,
  artifacts integer not null default 0,
  skills integer not null default 0,
  answer text not null default '',
  trace jsonb not null default '[]'::jsonb,
  created_at timestamptz not null default now()
);
create index if not exists atelier_runs_user_idx on barq.atelier_runs (user_id, created_at);
create index if not exists atelier_runs_ok_idx on barq.atelier_runs (ok, created_at);

create table if not exists barq.atelier_skills (
  user_id text primary key references barq.users(id) on delete cascade,
  enabled jsonb not null default '[]'::jsonb,
  updated_at timestamptz not null default now()
);

create table if not exists barq.atelier_docs (
  id uuid primary key default gen_random_uuid(),
  user_id text not null references barq.users(id) on delete cascade,
  name text not null,
  format text not null default 'txt',
  bytes bigint not null default 0,
  entries integer not null default 0,
  summary text not null default '',
  tree text not null default '',
  corpus text not null default '',
  report jsonb not null default '{}'::jsonb,
  created_at timestamptz not null default now()
);
create index if not exists atelier_docs_user_idx on barq.atelier_docs (user_id, created_at);
`;

const g = globalThis as typeof globalThis & {
  __barqSchemaReady?: Promise<void>;
};

async function run(): Promise<void> {
  try {
    await pool.query(DDL);
  } catch (first) {
    // two cold instances can race on CREATE TABLE — one retry is enough
    await new Promise((r) => setTimeout(r, 300));
    try {
      await pool.query(DDL);
    } catch {
      throw first;
    }
  }
}

/** Runs once per server instance; a failed attempt is retried on the next call. */
export function ensureSchema(): Promise<void> {
  if (!g.__barqSchemaReady) {
    g.__barqSchemaReady = run().catch((e) => {
      g.__barqSchemaReady = undefined;
      throw e;
    });
  }
  return g.__barqSchemaReady;
}
