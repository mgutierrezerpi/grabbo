class SpaController < ActionController::Base
  def index
    render file: Rails.public_path.join("app/index.html"), layout: false
  end
end
