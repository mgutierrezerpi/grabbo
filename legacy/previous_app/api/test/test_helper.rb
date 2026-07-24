ENV["RAILS_ENV"] ||= "test"

require "simplecov"
SimpleCov.start "rails" do
  enable_coverage :branch
  add_filter "/test/"
  add_filter "/config/"
  add_filter "/db/"
  add_filter "app/helpers/"
  add_filter "app/jobs/"
  add_filter "app/mailers/"
  add_filter "app/channels/"
  # ActiveAdmin DSL — declarative config, only executes when a given page is
  # rendered. Coverage here would require hitting every index/form which is
  # brittle; the resource registration itself is exercised at eager-load.
  add_filter "app/admin/"
  minimum_coverage line: 100, branch: 100 if ENV["CI"]
end

require_relative "../config/environment"
require "rails/test_help"
require "webmock/minitest"

WebMock.disable_net_connect!(allow_localhost: true)

module ActiveSupport
  class TestCase
    parallelize(workers: 1)
    fixtures :all
  end
end

module ActionDispatch
  class IntegrationTest
    include Committee::Rails::Test::Methods

    def committee_options
      @committee_options ||= {
        schema_path: Rails.root.join("docs", "openapi.yaml").to_s,
        prefix: "/api/v1",
        parse_response_by_content_type: false,
        strict_reference_validation: true
      }
    end
  end
end
