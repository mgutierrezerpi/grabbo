Rails.application.routes.draw do
  devise_for :admin_users, ActiveAdmin::Devise.config
  ActiveAdmin.routes(self)

  devise_for :users, skip: :all

  mount Miniswag::Ui::Engine => "/api/v1/docs"

  get "up" => "rails/health#show", as: :rails_health_check

  as :user do
    post   "/api/v1/login_codes", to: "api/v1/login_codes#create"
    post   "/api/v1/sessions",    to: "api/v1/sessions#create"
    delete "/api/v1/sessions",    to: "api/v1/sessions#destroy"
  end

  namespace :api do
    get "docs/openapi.yaml", to: "docs#openapi"

    namespace :v1 do
      get   "me", to: "users#show"
      patch "me", to: "users#update"
    end
  end

  # Public server-rendered landing page. No auth required.
  root "landing#index"

  # Public blog (server-rendered). Content is fetched from Directus CMS.
  get "/blog",       to: "blog_posts#index", as: :blog_posts
  get "/blog/:slug", to: "blog_posts#show",  as: :blog_post

  # SPA shell — React Router handles all nested client-side routes. Mounted
  # strictly under /app so it never shadows landing / API / admin paths.
  get "/app", to: "spa#index"
  get "/app/*path", to: "spa#index"
end
