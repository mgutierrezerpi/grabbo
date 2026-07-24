# Grabbo

Rails API + React SPA with a Directus CMS for content.

## Quick start

```bash
# 1. CMS (Directus)
docker compose up -d

# 2. API (Rails)
cd api
bundle install
rails db:setup
rails server

# 3. Web (React)
cd web
npm install
cp .env.example .env
npm run dev
```

## URLs

| Service | URL |
|---|---|
| Landing & Blog | http://localhost:3000 |
| API | http://localhost:3000/api/v1 |
| React SPA | http://localhost:5173 |
| Directus CMS | http://localhost:8055 |

## Credentials

| Service | User | Password |
|---|---|---|
| Directus CMS | `admin@grabbo.com` | `admin123` |
| Rails Admin Panel | `admin@example.com` | `password123` |

## Content management

All landing-page copy and blog posts live in **Directus** now, not the Rails database. Edit them at `http://localhost:8055` under the `blog_posts` and `landing_hero` collections.

## Tests

```bash
cd api && bundle exec rails test
cd web && npm test
```
