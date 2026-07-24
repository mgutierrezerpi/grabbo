require "test_helper"

class MarkdownHelperTest < ActionView::TestCase
  include MarkdownHelper

  test "blank input returns an empty html_safe string" do
    assert_equal "", render_markdown(nil)
    assert_predicate render_markdown(nil), :html_safe?
    assert_equal "", render_markdown("")
    assert_equal "", render_markdown("   ")
  end

  test "wraps output in a .markdown-content div" do
    html = render_markdown("Hello")
    assert_match(/\A<div class="markdown-content">/, html)
    assert_match(/<\/div>\z/, html)
  end

  test "renders headings, emphasis, and links" do
    html = render_markdown("# Title\n\nSome **bold** and *italic* with [link](https://example.com).")
    assert_match(%r{<h1[^>]*>.*Title</h1>}m, html)
    assert_match(%r{<strong>bold</strong>}, html)
    assert_match(%r{<em>italic</em>}, html)
    assert_match(%r{<a href="https://example.com">link</a>}, html)
  end

  test "auto-generates header IDs for anchor links" do
    html = render_markdown("## My Heading")
    assert_match(/id="my-heading"/, html)
  end

  test "renders GFM tables, code blocks, and task lists" do
    md = <<~MD
      | a | b |
      |---|---|
      | 1 | 2 |

      ```ruby
      puts :hi
      ```

      - [x] done
      - [ ] todo
    MD
    html = render_markdown(md)
    assert_match(%r{<table>.*<th>a</th>.*<td>1</td>}m, html)
    assert_match(%r{<pre lang="ruby"[^>]*>}, html)
    assert_match(/puts/, html)
    assert_match(%r{<input[^>]*checked}, html)
  end

  test "escapes raw HTML and dangerous tags" do
    html = render_markdown("Safe <script>alert(1)</script> and <iframe src='x'></iframe>")
    assert_no_match(/<script>/, html)
    assert_no_match(/<iframe/, html)
  end
end
