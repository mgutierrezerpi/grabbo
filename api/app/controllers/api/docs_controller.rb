module Api
  class DocsController < ApiController
    def openapi
      send_file Rails.root.join("docs", "openapi.yaml"),
                type: "text/yaml", disposition: :inline
    end
  end
end
