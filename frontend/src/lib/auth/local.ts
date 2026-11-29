const TOKEN_KEY = "frzr_local_token"

export function saveLocalToken(token: string): void {
  if (typeof window !== "undefined") {
    localStorage.setItem(TOKEN_KEY, token)
  }
}

export function getLocalToken(): string | null {
  if (typeof window === "undefined") return null
  return localStorage.getItem(TOKEN_KEY)
}

export async function clearLocalToken(): Promise<void> {
  if (typeof window !== "undefined") {
    localStorage.removeItem(TOKEN_KEY)
  }
  await fetch("/api/auth/logout", { method: "POST" }).catch(() => {})
}
