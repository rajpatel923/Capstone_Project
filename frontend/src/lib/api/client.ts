const IS_LOCAL = process.env.NEXT_PUBLIC_AUTH_MODE === "local"
const API_URL = process.env.NEXT_PUBLIC_API_URL ?? "http://localhost:8000"

export class APIError extends Error {
  constructor(
    public status: number,
    public code?: string,
    message?: string,
  ) {
    super(message ?? `HTTP ${status}`)
  }
}

export async function apiFetch<T>(
  path: string,
  getToken: () => Promise<string | null>,
  options: RequestInit = {},
): Promise<T> {
  let url: string
  let authHeader: Record<string, string> = {}

  if (IS_LOCAL) {
    // Proxy through Next.js so the JWT stays in the HttpOnly cookie and
    // never touches client JS. getToken is not called in this branch.
    url = `/api/backend${path}`
  } else {
    url = `${API_URL}${path}`
    const token = await getToken()
    if (token) authHeader = { Authorization: `Bearer ${token}` }
  }

  const res = await fetch(url, {
    ...options,
    headers: {
      "Content-Type": "application/json",
      ...authHeader,
      ...(options.headers as Record<string, string> | undefined),
    },
  })
  if (!res.ok) {
    const body = await res.json().catch(() => ({}))
    throw new APIError(res.status, body?.detail, body?.detail ?? `HTTP ${res.status}`)
  }
  if (res.status === 204) return undefined as T
  return res.json() as Promise<T>
}
