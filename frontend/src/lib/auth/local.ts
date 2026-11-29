const TOKEN_KEY = "frzr_local_token"
const COOKIE_NAME = "frzr_local_token"

export function saveLocalToken(token: string): void {
  localStorage.setItem(TOKEN_KEY, token)
  document.cookie = `${COOKIE_NAME}=${token}; path=/; SameSite=Strict`
}

export function getLocalToken(): string | null {
  if (typeof window === "undefined") return null
  return localStorage.getItem(TOKEN_KEY)
}

export function clearLocalToken(): void {
  if (typeof window !== "undefined") {
    localStorage.removeItem(TOKEN_KEY)
  }
  document.cookie = `${COOKIE_NAME}=; path=/; max-age=0`
}
