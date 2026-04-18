Rails.application.routes.draw do
  devise_for :admin_users, ActiveAdmin::Devise.config
  ActiveAdmin.routes(self)

  devise_for :users, skip: :all

  mount Miniswag::Ui::Engine => "/api/v1/docs"

  get "up" => "rails/health#show", as: :rails_health_check

  as :user do
    post   "/api/v1/sessions", to: "api/v1/sessions#create"
    delete "/api/v1/sessions", to: "api/v1/sessions#destroy"
  end

  namespace :api do
    get "docs/openapi.yaml", to: "docs#openapi"

    namespace :v1 do
      post "users", to: "users#create"

      get   "me", to: "users#show"
      patch "me", to: "users#update"
    end
  end

  # SPA fallback — serve the vite-built index.html for every non-API, non-admin
  # path so React Router can handle client-side routes.
  root "spa#index"
  get "*path", to: "spa#index",
    constraints: ->(req) {
      !req.path.start_with?("/api", "/admin", "/up", "/rails", "/assets")
    }
end
