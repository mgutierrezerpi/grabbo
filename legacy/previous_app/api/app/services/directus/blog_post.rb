module Directus
  class BlogPost
    KINDS = %w[a b c].freeze

    attr_reader :id, :title, :slug, :excerpt, :body, :kind, :meta_label,
                :published_at, :hero_image_id, :hero_image_url, :status

    def initialize(attrs)
      @id            = attrs["id"]
      @status        = attrs["status"]
      @title         = attrs["title"]
      @slug          = attrs["slug"]
      @excerpt       = attrs["excerpt"]
      @body          = attrs["body"]
      @kind          = attrs["kind"]
      @meta_label    = attrs["meta_label"]
      @published_at  = parse_time(attrs["published_at"])
      @hero_image_id = attrs["hero_image"]
      @hero_image_url = attrs["hero_image_url"].presence
    end

    # ------------------------------------------------------------------
    # Scopes (return a Collection so chaining works like ActiveRecord)
    # ------------------------------------------------------------------
    def self.published
      Collection.new(all.select(&:published?))
    end

    def self.recent
      Collection.new(all.sort_by { |p| p.published_at || Time.at(0) }.reverse)
    end

    def self.all
      Collection.new(
        client.items("blog_posts", filter: { status: { _eq: "published" } },
                                   sort: "-published_at",
                                   fields: "*")
              .map { |attrs| new(attrs) }
      )
    end

    def self.find_by!(slug:)
      post = all.find { |p| p.slug == slug && p.published? }
      raise ActiveRecord::RecordNotFound, "BlogPost not found: #{slug}" unless post

      post
    end

    def published?
      status == "published" && published_at.present? && published_at <= Time.current
    end

    def to_param
      slug
    end

    def hero_image_attached?
      hero_image_id.present?
    end

    def hero_image_url
      return @hero_image_url if @hero_image_url.present?
      return nil unless hero_image_id.present?

      "#{DirectusClient.config[:url]}/assets/#{hero_image_id}"
    end

    # ------------------------------------------------------------------
    # Array-like collection that supports scope chaining.
    # ------------------------------------------------------------------
    class Collection
      include Enumerable

      delegate :any?, :each, :first, :last, :empty?, :size, :length, :[],
               :map, :select, :reject, :to_a, to: :@records

      def initialize(records)
        @records = records
      end

      def recent
        self.class.new(@records.sort_by { |p| p.published_at || Time.at(0) }.reverse)
      end

      def limit(n)
        self.class.new(@records.first(n))
      end

      def published
        self.class.new(@records.select(&:published?))
      end
    end

    private

    def self.client
      DirectusClient.instance
    end

    def parse_time(value)
      return nil if value.blank?

      Time.parse(value)
    rescue ArgumentError
      nil
    end
  end
end
