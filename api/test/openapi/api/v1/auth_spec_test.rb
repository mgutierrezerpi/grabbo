require "openapi_helper"

class Api::V1::AuthSpecTest < Miniswag::TestCase
  USER_DATA = {
    type: :object,
    properties: {
      data: {
        type: :object,
        properties: {
          id:   { type: :string },
          type: { type: :string, example: "user" },
          attributes: {
            type: :object,
            properties: {
              email:      { type: :string, example: "user@example.com" },
              name:       { type: :string, nullable: true, example: "Test User" },
              created_at: { type: :string, format: "date-time" }
            }
          }
        }
      }
    }
  }.freeze

  ERROR_SCHEMA = {
    type: :object,
    properties: {
      errors: { type: :array, items: { type: :object, properties: {
        title: { type: :string }, detail: { type: :string }
      } } }
    }
  }.freeze

  path "/login_codes" do
    post "Request a one-time login code by email" do
      tags "Auth"
      consumes "application/json"
      produces "application/json"

      parameter name: :body, in: :body, schema: {
        type: :object, required: %w[user], properties: {
          user: {
            type: :object, required: %w[email],
            properties: {
              email: { type: :string, example: "user@example.com" },
              name:  { type: :string, example: "Optional name for new accounts" }
            }
          }
        }
      }

      response 202, "code dispatched (always returns 202 for valid emails)" do
        params { { body: { user: { email: "spec@example.com", name: "Spec User" } } } }
        run_test!
      end

      response 422, "invalid email" do
        schema ERROR_SCHEMA
        params { { body: { user: { email: "" } } } }
        run_test!
      end
    end
  end

  path "/sessions" do
    post "Verify a login code and receive a JWT" do
      tags "Auth"
      consumes "application/json"
      produces "application/json"

      parameter name: :body, in: :body, schema: {
        type: :object, required: %w[user], properties: {
          user: {
            type: :object, required: %w[email code],
            properties: {
              email: { type: :string, example: "user@example.com" },
              code:  { type: :string, example: "123456" }
            }
          }
        }
      }

      response 200, "signed in — JWT in Authorization header" do
        schema USER_DATA
        params { { body: { user: { email: "user@example.com", code: "123456" } } } }
        run_test!
      end

      response 401, "invalid or expired code" do
        schema ERROR_SCHEMA
        params { { body: { user: { email: "user@example.com", code: "000000" } } } }
        run_test!
      end
    end

    delete "Log out and revoke the current JWT" do
      tags "Auth"
      produces "application/json"
      parameter name: "Authorization", in: :header, type: :string,
        description: "Bearer token", example: "Bearer eyJ..."

      response 204, "logged out" do
        params do
          code = LoginCode.issue!(user: User.find_by(email: "user@example.com"))
          post "/api/v1/sessions",
               params: { user: { email: "user@example.com", code: code.code } }.to_json,
               headers: { "Content-Type" => "application/json" }
          { "Authorization": response.headers["Authorization"] }
        end
        run_test!
      end
    end
  end

  path "/me" do
    get "Current user profile" do
      tags "Auth"
      produces "application/json"
      parameter name: "Authorization", in: :header, type: :string,
        description: "Bearer token"

      response 200, "current user" do
        schema USER_DATA
        params do
          code = LoginCode.issue!(user: User.find_by(email: "user@example.com"))
          post "/api/v1/sessions",
               params: { user: { email: "user@example.com", code: code.code } }.to_json,
               headers: { "Content-Type" => "application/json" }
          { "Authorization": response.headers["Authorization"] }
        end
        run_test!
      end

      response 401, "missing or invalid token" do
        schema ERROR_SCHEMA
        params { {} }
        run_test!
      end
    end

    patch "Update current user's profile" do
      tags "Auth"
      consumes "application/json"
      produces "application/json"
      parameter name: "Authorization", in: :header, type: :string
      parameter name: :body, in: :body, schema: {
        type: :object,
        properties: {
          user: {
            type: :object,
            properties: {
              name: { type: :string, example: "Updated Name" }
            }
          }
        }
      }

      response 200, "profile updated" do
        schema USER_DATA
        params do
          code = LoginCode.issue!(user: User.find_by(email: "user@example.com"))
          post "/api/v1/sessions",
               params: { user: { email: "user@example.com", code: code.code } }.to_json,
               headers: { "Content-Type" => "application/json" }
          { "Authorization": response.headers["Authorization"],
            body: { user: { name: "Spec Updated" } } }
        end
        run_test!
      end
    end
  end
end
