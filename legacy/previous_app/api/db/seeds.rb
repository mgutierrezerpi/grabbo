require "open-uri"

if Rails.env.development?
  # ---- Users ----------------------------------------------------------------
  AdminUser.find_or_create_by!(email: "admin@example.com") do |u|
    u.password = "password123"
  end

  # User auth is passwordless (login codes); just stake out a couple of accounts.
  User.find_or_create_by!(email: "user@example.com")   { |u| u.name = "Test User" }
  User.find_or_create_by!(email: "client@example.com") { |u| u.name = "Client" }

  # Content (blog posts, landing hero, media) now lives in Directus.
  # Seed Directus via the CMS admin UI at http://localhost:8055 or via its
  # REST API instead of populating local ActiveRecord tables.
end
