module MarkdownHelper
  # GitHub-flavored markdown with autolinking, strikethrough, tables, task
  # lists, and footnotes. Header IDs are auto-generated for anchor links.
  # Output is sanitized via Commonmarker's safe rendering options (no raw
  # HTML execution; user-supplied <script> is escaped).
  COMMONMARKER_OPTIONS = {
    parse: { smart: true },
    render: {
      hardbreaks: false,
      github_pre_lang: true,
      unsafe: false,
      escape: false
    },
    extension: {
      strikethrough: true,
      tagfilter: true,
      table: true,
      autolink: true,
      tasklist: true,
      footnotes: true,
      header_ids: ""
    }
  }.freeze

  def render_markdown(text)
    return "".html_safe if text.blank?

    html = Commonmarker.to_html(text.to_s, options: COMMONMARKER_OPTIONS)
    content_tag(:div, html.html_safe, class: "markdown-content")
  end
end
