class ApiController < ActionController::API
  rescue_from ActionController::ParameterMissing do |e|
    render_error ErrorSerializer.from_message(title: "Missing Parameter", detail: e.message),
                 status: :bad_request
  end

  protected

  def render_resource(serializer, status: :ok)
    render json: serializer.serializable_hash, status: status
  end

  def render_error(serializer, status: :unprocessable_entity)
    render json: serializer.serializable_hash, status: status
  end
end
