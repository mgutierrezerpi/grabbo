require "net/http"
require "json"
require "uri"

class DirectusClient
  class Error < StandardError; end
  class NotFound < Error; end

  def self.config
    @config ||= begin
      erb = ERB.new(Rails.root.join("config/directus.yml").read)
      yaml = YAML.safe_load(erb.result, permitted_classes: [], aliases: true)
      yaml[Rails.env].with_indifferent_access
    end
  end

  def self.instance
    @instance ||= new(config[:url], config[:token])
  end

  def initialize(base_url, token = nil)
    @base_url = URI.parse(base_url.to_s.chomp("/"))
    @token = token.presence
  end

  # GET /items/:collection with optional query params
  def items(collection, params = {})
    path = "/items/#{collection}"
    query = build_query(params)
    request(:get, "#{path}?#{query}")
  end

  # GET /items/:collection — singleton read
  def singleton(collection)
    request(:get, "/items/#{collection}")
  end

  private

  def request(method, path)
    uri = @base_url.dup
    uri.path = path.split("?").first
    uri.query = path.split("?").second if path.include?("?")

    req = Net::HTTP.const_get(method.to_s.capitalize).new(uri)
    req["Accept"] = "application/json"
    req["Authorization"] = "Bearer #{@token}" if @token

    res = Net::HTTP.start(uri.hostname, uri.port, use_ssl: uri.scheme == "https") do |http|
      http.open_timeout = 5
      http.read_timeout = 10
      http.request(req)
    end

    case res
    when Net::HTTPSuccess
      JSON.parse(res.body)["data"]
    when Net::HTTPNotFound
      raise NotFound, "Directus: #{path} not found"
    else
      raise Error, "Directus #{res.code}: #{res.body}"
    end
  end

  def build_query(params, prefix = nil)
    params.flat_map do |key, value|
      full_key = prefix ? "#{prefix}[#{key}]" : key.to_s
      if value.is_a?(Hash)
        build_query(value, full_key)
      else
        "#{full_key}=#{CGI.escape(value.to_s)}"
      end
    end.join("&")
  end
end
