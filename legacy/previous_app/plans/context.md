# Grabbo — Context

## What it is

Grabbo is a subscription-backed discount marketplace for real-world meal deals (and related items) sold in physical stores. Subscribers unlock deeply discounted prices in-store by presenting a personal QR/barcode at checkout. Stores scan the code to validate the customer's active subscription and apply the deal price.

## Who it's for

- **Customers** — people who eat out / shop regularly and want access to discounted meals and store offers in exchange for a low monthly fee.
- **Partner stores** — restaurants and retailers who list meal deals on Grabbo to drive foot traffic, validate subscribers at the register, and redeem codes.
- **Operators (us)** — manage the catalog of deals, partner stores, subscribers, billing, and support.

## Surfaces

- **Mobile app** (`mobile/`) — primary customer experience: browse deals, show QR/barcode, manage subscription.
- **Web app** (`web/`) — equivalent customer experience in the browser, plus any landing / marketing surface.
- **API** (`api/`) — Rails backend that powers mobile + web, handles auth, subscriptions, billing webhooks, deal catalog, and redemption validation.
- **Admin** — ActiveAdmin in the Rails API for operators to manage stores, deals, subscribers, and subscriptions.

## Subscription model

- **Free trial:** first month free on signup.
- **Paid tier:** ~$1/month (final price TBD) after trial.
- **Billing cadence:** customer can choose **monthly** or **annual** (annual at a discount vs. 12× monthly).
- **Holiday / pause:** customer can pause their subscription for a bounded window (e.g. when traveling or not using the service) without fully canceling. Paused subscriptions don't bill and don't grant discounts; resume restores access.
- **Payments:** handled via **Lemon Squeezy** (checkout + webhooks + customer portal). Grabbo stores only the references it needs (customer id, subscription id, status) and reacts to webhook events as the source of truth for billing state.

## Redemption flow (in-store)

1. Customer opens Grabbo (mobile or web) and views their personal QR/barcode.
2. Partner store scans the code at the register.
3. Grabbo validates: subscription is **active** (not paused, not canceled, not past-due) → deal price is authorized.
4. Redemption is recorded (who, where, which deal, when) for analytics, fraud signals, and partner reconciliation.

## Non-goals (for now)

- No marketplace payments between customer and store through Grabbo — the customer pays the store directly at the counter; Grabbo is the discount/eligibility layer, not the payment processor for the meal itself.
- No delivery / logistics — Grabbo is in-person only at launch.
- No loyalty points, gift cards, or referrals at launch (can come later).

## Key constraints / open questions

- **Fraud / sharing:** QR/barcode must be bound to an active subscriber and hard to share (rotating codes, short-lived tokens, or device-bound tokens — to decide).
- **Offline scanning:** partner stores may have flaky connectivity; need to decide whether validation is strictly online or supports a short offline-tolerant mode.
- **Store-side tooling:** whether partner stores use a dedicated Grabbo scanning app, a web page, or integrate via POS — to decide.
- **Geography / currency:** launch region and currency drive Lemon Squeezy configuration and pricing display — to decide.
- **Pause policy:** max pause duration, how many pauses per year, whether pause extends billing date — to decide.

## Related plans

Follow-up plans in this folder will break down: subscription + Lemon Squeezy integration, QR/barcode + redemption, partner store tooling, admin surfaces, and the mobile/web client work.
