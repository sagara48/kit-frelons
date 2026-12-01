/** Script à coller une fois dans Supabase (SQL Editor → New query → Run) : équipes, membres et fiches partagées,
 *  protégés par les comptes (Supabase Auth). Peut être relancé sans risque. */
export const SQL_PARTAGE = `-- Appli Frelons : équipes et partage des nids, ruchers et pièges (comptes Supabase)

-- équipes et membres
create table if not exists equipe (
  id uuid primary key default gen_random_uuid(),
  nom text not null,
  code text not null unique,            -- code d'invitation, à donner aux équipiers
  cree_le timestamptz not null default now()
);
create table if not exists membre (
  equipe uuid not null references equipe (id) on delete cascade,
  utilisateur uuid not null default auth.uid(),
  nom text,
  email text,
  admin boolean not null default false,
  rejoint_le timestamptz not null default now(),
  primary key (equipe, utilisateur)
);

-- fiches partagées (nids, ruchers, pièges)
create table if not exists fiche (
  uid text primary key,
  equipe uuid not null references equipe (id) on delete cascade,
  type text not null check (type in ('nid', 'rucher', 'piege')),
  data jsonb not null,
  maj_ms bigint not null,
  supprime boolean not null default false,
  auteur text,
  recu timestamptz not null default clock_timestamp()
);
create index if not exists fiche_equipe_recu on fiche (equipe, recu);

-- la modification la plus récente gagne ; date de réception posée par le serveur
create or replace function fiche_avant() returns trigger language plpgsql set search_path = public as $$
begin
  if tg_op = 'UPDATE' and (new.maj_ms <= old.maj_ms or new.equipe <> old.equipe) then
    return null;
  end if;
  -- une date dans le futur gagnerait tous les conflits ; une fiche énorme remplirait la base
  if new.maj_ms > (extract(epoch from clock_timestamp()) * 1000)::bigint + 86400000 then raise exception 'date de modification dans le futur'; end if;
  if octet_length(new.data::text) > 100000 then raise exception 'fiche trop grosse'; end if;
  if new.type not in ('nid', 'rucher', 'piege') then raise exception 'type de fiche inconnu'; end if;
  new.recu := clock_timestamp();
  return new;
end $$;
drop trigger if exists fiche_avant on fiche;
create trigger fiche_avant before insert or update on fiche for each row execute function fiche_avant();

-- équipes de l'utilisateur connecté, et équipes dont il est responsable
create or replace function mes_equipes() returns setof uuid language sql stable security definer set search_path = public as $$
  select equipe from membre where utilisateur = auth.uid()
$$;
create or replace function est_admin(p_equipe uuid) returns boolean language sql stable security definer set search_path = public as $$
  select exists (select 1 from membre where equipe = p_equipe and utilisateur = auth.uid() and admin)
$$;

alter table equipe enable row level security;
alter table membre enable row level security;
alter table fiche enable row level security;
drop policy if exists equipe_lire on equipe;
create policy equipe_lire on equipe for select to authenticated using (id in (select mes_equipes()));
drop policy if exists membre_lire on membre;
create policy membre_lire on membre for select to authenticated using (equipe in (select mes_equipes()));
drop policy if exists membre_retirer on membre;
create policy membre_retirer on membre for delete to authenticated using (utilisateur = auth.uid() or est_admin(equipe));
drop policy if exists membre_nom on membre;
create policy membre_nom on membre for update to authenticated using (utilisateur = auth.uid()) with check (utilisateur = auth.uid());
drop policy if exists fiche_equipe on fiche;
create policy fiche_equipe on fiche for all to authenticated
  using (equipe in (select mes_equipes())) with check (equipe in (select mes_equipes()));
grant select on equipe to authenticated;
grant select, delete, update (nom) on membre to authenticated;
grant select, insert, update on fiche to authenticated;
revoke all on equipe, membre, fiche from anon;

-- créer une équipe (le créateur en est responsable), la rejoindre avec son code, changer le code
-- code d'invitation : 12 caractères tirés par le générateur cryptographique (60 bits), sans 0/O/1/I pour la lecture
create extension if not exists pgcrypto with schema extensions;
create or replace function nouveau_code_aleatoire() returns text language plpgsql volatile set search_path = public, extensions as $$
declare
  a constant text := 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  b bytea := extensions.gen_random_bytes(12);
  c text := '';
begin
  for i in 0..11 loop
    c := c || substr(a, (get_byte(b, i) % 32) + 1, 1);
    if i in (3, 7) then c := c || '-'; end if;
  end loop;
  return c;
end $$;
-- essais de codes : 10 par heure et par compte au plus (un code ne se devine pas en essayant)
create table if not exists essai_code (utilisateur uuid not null default auth.uid(), t timestamptz not null default now());
create index if not exists essai_code_u on essai_code (utilisateur, t);
alter table essai_code enable row level security;
revoke all on essai_code from anon, authenticated;
create or replace function creer_equipe(p_nom text, p_mon_nom text) returns equipe language plpgsql security definer set search_path = public as $$
declare e equipe;
begin
  if auth.uid() is null then raise exception 'connexion requise'; end if;
  insert into equipe (nom, code) values (coalesce(nullif(trim(p_nom), ''), 'Équipe'), nouveau_code_aleatoire()) returning * into e;
  insert into membre (equipe, utilisateur, nom, email, admin) values (e.id, auth.uid(), p_mon_nom, auth.jwt() ->> 'email', true);
  return e;
end $$;
create or replace function rejoindre_equipe(p_code text, p_mon_nom text) returns equipe language plpgsql security definer set search_path = public as $$
declare e equipe;
begin
  if auth.uid() is null then raise exception 'connexion requise'; end if;
  if (select count(*) from essai_code where utilisateur = auth.uid() and t > now() - interval '1 hour') >= 10 then
    raise exception 'trop d''essais de code : réessayez dans une heure';
  end if;
  insert into essai_code (utilisateur) values (auth.uid());
  delete from essai_code where t < now() - interval '1 day';
  select * into e from equipe where code = upper(trim(p_code));
  -- code inconnu : réponse vide (pas d'erreur, sinon l'essai noté ci-dessus serait annulé avec elle)
  if not found then return null; end if;
  insert into membre (equipe, utilisateur, nom, email) values (e.id, auth.uid(), p_mon_nom, auth.jwt() ->> 'email')
    on conflict (equipe, utilisateur) do update set nom = excluded.nom;
  return e;
end $$;
create or replace function changer_code(p_equipe uuid) returns text language plpgsql security definer set search_path = public as $$
declare c text;
begin
  if not est_admin(p_equipe) then raise exception 'réservé au responsable de l''équipe'; end if;
  update equipe set code = nouveau_code_aleatoire() where id = p_equipe returning code into c;
  return c;
end $$;
create or replace function nommer_admin(p_equipe uuid, p_utilisateur uuid, p_admin boolean) returns void language plpgsql security definer set search_path = public as $$
begin
  if not est_admin(p_equipe) then raise exception 'réservé au responsable de l''équipe'; end if;
  update membre set admin = p_admin where equipe = p_equipe and utilisateur = p_utilisateur;
end $$;
revoke execute on function creer_equipe, rejoindre_equipe, changer_code, nommer_admin, mes_equipes, est_admin, nouveau_code_aleatoire from anon, public;
revoke execute on function nouveau_code_aleatoire from authenticated;
grant execute on function creer_equipe, rejoindre_equipe, changer_code, nommer_admin, mes_equipes, est_admin to authenticated;
-- sauvegardes automatiques du carnet (chacun ne voit que les siennes)
create table if not exists sauvegarde (
  id uuid primary key default gen_random_uuid(),
  utilisateur uuid not null default auth.uid(),
  cree_le timestamptz not null default now(),
  appareil text,
  nids integer,
  taille integer,
  donnees jsonb not null
);
create index if not exists sauvegarde_utilisateur on sauvegarde (utilisateur, cree_le desc);
alter table sauvegarde enable row level security;
drop policy if exists sauvegarde_moi on sauvegarde;
create policy sauvegarde_moi on sauvegarde for all to authenticated using (utilisateur = auth.uid()) with check (utilisateur = auth.uid());
grant select, insert, delete on sauvegarde to authenticated;
revoke all on sauvegarde from anon;
-- 20 Mo au plus par sauvegarde, 10 sauvegardes gardées par compte
create or replace function sauvegarde_avant() returns trigger language plpgsql security definer set search_path = public as $$
begin
  if octet_length(new.donnees::text) > 20000000 then raise exception 'sauvegarde trop grosse'; end if;
  new.utilisateur := auth.uid();
  delete from sauvegarde where utilisateur = auth.uid() and id not in (select id from sauvegarde where utilisateur = auth.uid() order by cree_le desc limit 9);
  return new;
end $$;
drop trigger if exists sauvegarde_avant on sauvegarde;
create trigger sauvegarde_avant before insert on sauvegarde for each row execute function sauvegarde_avant();

-- équipe en direct : position de chacun pendant une sortie (une ligne par équipier, écrasée toutes les 30 s)
create table if not exists presence (
  equipe uuid not null references equipe (id) on delete cascade,
  utilisateur uuid not null default auth.uid(),
  nom text,
  lat double precision not null,
  lon double precision not null,
  tag integer,
  nid_lat double precision,
  nid_lon double precision,
  nid_err real,
  maj timestamptz not null default now(),
  primary key (equipe, utilisateur)
);
alter table presence enable row level security;
drop policy if exists presence_lire on presence;
create policy presence_lire on presence for select to authenticated using (equipe in (select mes_equipes()) and maj > now() - interval '1 day');
drop policy if exists presence_ecrire on presence;
create policy presence_ecrire on presence for insert to authenticated with check (utilisateur = auth.uid() and equipe in (select mes_equipes()));
drop policy if exists presence_maj on presence;
create policy presence_maj on presence for update to authenticated using (utilisateur = auth.uid()) with check (utilisateur = auth.uid() and equipe in (select mes_equipes()));
drop policy if exists presence_retirer on presence;
create policy presence_retirer on presence for delete to authenticated using (utilisateur = auth.uid());
grant select, insert, update, delete on presence to authenticated;
revoke all on presence from anon;
`;
