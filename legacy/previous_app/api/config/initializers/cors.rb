Rails.application.config.middleware.insert_before 0, Rack::Cors do
  allow do
    origins ENV.fetch("CORS_ORIGINS", "*").split(",").map(&:strip)
    resource "/api/*",
             headers: :any,
             expose: [ "Authorization" ],
             methods: [ :get, :post, :put, :patch, :delete, :options, :head ]
  end
end
