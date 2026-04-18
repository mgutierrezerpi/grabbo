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

  path "/users" do
    post "Sign up a new user" do
      tags "Auth"
      consumes "application/json"
      produces "application/json"

      parameter name: :body, in: :body, schema: {
        type: :object, required: %w[user], properties: {
          user: {
            type: :object, required: %w[email password],
            properties: {
              email:    { type: :string, example: "new@example.com" },
              password: { type: :string, example: "password123" },
              name:     { type: :string, example: "New User" }
            }
          }
        }
      }

      response 201, "user created, JWT returned in Authorization header" do
        schema USER_DATA
        params { { body: { user: { email: "spec-new@example.com", password: "password123", name: "Spec New" } } } }
        run_test!
      end

      response 422, "validation errors" do
        schema ERROR_SCHEMA
        params { { body: { user: { email: "", password: "x" } } } }
        run_test!
      end
    end
  end

  path "/sessions" do
    post "Log in and receive a JWT" do
      tags "Auth"
      consumes "application/json"
      produces "application/json"

      parameter name: :body, in: :body, schema: {
        type: :object, required: %w[user], properties: {
          user: {
            type: :object, required: %w[email password],
            properties: {
              email:    { type: :string, example: "user@example.com" },
              password: { type: :string, example: "password123" }
            }
          }
        }
      }

      response 200, "signed in — JWT in Authorization header" do
        schema USER_DATA
        params { { body: { user: { email: "user@example.com", password: "password123" } } } }
        run_test!
      end

      response 401, "invalid credentials" do
        schema ERROR_SCHEMA
        params { { body: { user: { email: "user@example.com", password: "wrong" } } } }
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
          post "/api/v1/sessions",
               params: { user: { email: "user@example.com", password: "password123" } }.to_json,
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
          post "/api/v1/sessions",
               params: { user: { email: "user@example.com", password: "password123" } }.to_json,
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
          post "/api/v1/sessions",
               params: { user: { email: "user@example.com", password: "password123" } }.to_json,
               headers: { "Content-Type" => "application/json" }
          { "Authorization": response.headers["Authorization"],
            body: { user: { name: "Spec Updated" } } }
        end
        run_test!
      end
    end
  end
end
