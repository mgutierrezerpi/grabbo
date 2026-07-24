import { Controller } from "@hotwired/stimulus"

export default class extends Controller {
  static targets = ["prompt", "category", "plan", "headline", "summary"]

  connect() {
    this.observeReveals()
    this.update()
  }

  disconnect() {
    if (this.revealObserver) this.revealObserver.disconnect()
  }

  update() {
    const categories = this.categoryTargets
      .filter((category) => category.checked)
      .map((category) => category.value)

    const prompt = this.promptTarget.value.trim()
    const categoryText = categories.length > 0 ? categories.join(", ") : "no categories"
    const headline = this.headlineFromPrompt(prompt)

    this.headlineTarget.textContent = headline
    this.summaryTarget.textContent = `A shoppable page generated from ${categoryText}.`
    this.planTarget.textContent = `Use ${categoryText} to assemble hero copy, product sections, cross-sells, and checkout-ready calls to action.`
  }

  headlineFromPrompt(prompt) {
    if (!prompt) return "Generated product landing page"

    const cleaned = prompt
      .replace(/^build\s+/i, "")
      .replace(/^create\s+/i, "")
      .split(/[.!?]/)[0]
      .trim()

    if (!cleaned) return "Generated product landing page"

    return cleaned.charAt(0).toUpperCase() + cleaned.slice(1)
  }

  observeReveals() {
    const revealElements = this.element.querySelectorAll("[data-reveal]")

    if (!("IntersectionObserver" in window)) {
      revealElements.forEach((element) => element.classList.add("is-visible"))
      return
    }

    this.revealObserver = new IntersectionObserver(
      (entries) => {
        entries.forEach((entry) => {
          if (!entry.isIntersecting) return

          entry.target.classList.add("is-visible")
          this.revealObserver.unobserve(entry.target)
        })
      },
      { rootMargin: "0px 0px -12% 0px", threshold: 0.12 },
    )

    revealElements.forEach((element) => this.revealObserver.observe(element))
  }
}
