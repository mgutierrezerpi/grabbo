require "test_helper"
require "miniswag"
require "miniswag/test_case"
require "minitest/miniswag_plugin"
Minitest.extensions << "miniswag" unless Minitest.extensions.include?("miniswag")

Miniswag.configure do |config|
  config.openapi_root = Rails.root.join("docs").to_s
  config.openapi_format = :yaml

  config.openapi_specs = {
    "openapi.yaml" => {
      openapi: "3.0.3",
      info: {
        title: "Grabbo API",
        version: "1.0.0",
        description: "Grabbo JSON:API for the React web client."
      },
      paths: {},
      servers: [ { url: "/api/v1" } ]
    }
  }
end
