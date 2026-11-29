# Final Security Fix Report — feat/local-auth-mode

Date: 2026-11-28

## Summary

All 7 security/quality fixes applied in one commit on the `feat/local-auth-mode` branch.

---

## Fix 1 (Critical): HttpOnly Cookie via Server-Side Route Handler

**Problem:** `saveLocalToken` was writing a `document.cookie` without `HttpOnly`, making the JWT accessible to any XSS payload.

**Changes:**
- Created `frontend/src/app/api/auth/login/route.ts` — Next.js Route Handler that proxies the login request to the backend and sets `frzr_local_token` as an HttpOnly, SameSite=strict cookie server-side.
- Created `frontend/src/app/api/auth/logout/route.ts` — Route Handler that clears the HttpOnly cookie by setting `maxAge: 0`.
- Updated `frontend/src/lib/auth/local.ts`:
  - `saveLocalToken`: removed `document.cookie` line; added SSR guard (`typeof window !== "undefined"`).
  - `clearLocalToken`: made `async`, added full SSR guard, now calls `/api/auth/logout` to clear the HttpOnly cookie server-side.
- Updated `frontend/src/hooks/use-app-auth.ts`: `signOut` now `await`s `clearLocalToken()` and both branches return `Promise<void>`.
- Updated `frontend/src/app/sign-in/local/page.tsx`: fetch target changed from `${API_URL}/auth/login` to `/api/auth/login`; removed `API_URL` constant.
- Updated `docker-compose.yml`: added `BACKEND_API_URL: ${BACKEND_API_URL:-http://api:8000}` to web service build args and environment.
- Updated `frontend/Dockerfile`: added `ARG BACKEND_API_URL` and `ENV BACKEND_API_URL=$BACKEND_API_URL` in the builder stage.

---

## Fix 2 (Important): Rate Limiting on /auth/login

**Problem:** The `/auth/login` endpoint had no rate limiting, allowing brute-force attacks.

**Change:** Applied `@limiter.limit(f"{settings.rate_limit_per_minute}/minute")` decorator to `local_login` in `backend/app/routers/auth.py`. Added `request: Request` parameter (required by slowapi).

---

## Fix 3 (Important): Timing-Safe Username Comparison

**Problem:** Short-circuit `or` evaluation meant `verify_local_password` was not called when username was wrong, leaking timing information.

**Change:** Replaced with separate evaluations:
```python
username_ok = hmac_mod.compare_digest(body.username, settings.local_admin_username)
password_ok = verify_local_password(body.password)  # always called
if not username_ok or not password_ok:
    raise HTTPException(...)
```
`hmac.compare_digest` provides constant-time username comparison.

---

## Fix 4 (Minor): Literal Type for auth_mode

**Change:** `backend/app/core/config.py` — `auth_mode: str = "clerk"` changed to `auth_mode: Literal["clerk", "local"] = "clerk"`.

---

## Fix 5 (Minor): Blank Line Before totp_encryption_key

**Change:** Added blank line between `local_jwt_expire_minutes` and `totp_encryption_key` in `backend/app/core/config.py`.

---

## Fix 6 (Minor): Move verify_local_token Import to Top Level

**Change:** `backend/app/core/dependencies.py` — moved `from app.core.security import verify_local_token` from inside `_require_admin_local` to the top-level import block alongside `get_clerk_payload`, `hash_api_key`, `get_clerk_user_role`.

---

## Fix 7 (Minor): htmlFor/id on Login Form

**Change:** `frontend/src/app/sign-in/local/page.tsx` — added `id="username"` / `htmlFor="username"` and `id="password"` / `htmlFor="password"` for proper label-input association.

---

## Verification Results

| Check | Result |
|-------|--------|
| `pytest tests/ -v` | 36 passed, 4 pre-existing failures (unchanged) |
| `npm run build` | 0 TypeScript errors, clean build |
| `docker compose config --quiet` | Valid YAML, no errors |
