module Directus
  class LandingHero
    attr_reader :id, :heading, :subheading,
                :primary_cta_label, :primary_cta_url,
                :secondary_cta_label, :secondary_cta_url,
                :image_id, :background_image_url

    def initialize(attrs)
      @id                    = attrs["id"]
      @heading               = attrs["heading"]
      @subheading            = attrs["subheading"]
      @primary_cta_label     = attrs["primary_cta_label"]
      @primary_cta_url       = attrs["primary_cta_url"]
      @secondary_cta_label   = attrs["secondary_cta_label"]
      @secondary_cta_url     = attrs["secondary_cta_url"]
      @image_id              = attrs["image"]
      @background_image_url  = attrs["background_image_url"].presence
    end

    def self.current
      attrs = client.singleton("landing_hero")
      new(attrs || {})
    end

    def image_attached?
      image_id.present?
    end

    def image_url
      return nil unless image_id.present?

      "#{DirectusClient.config[:url]}/assets/#{image_id}"
    end

    private

    def self.client
      DirectusClient.instance
    end
  end
end
