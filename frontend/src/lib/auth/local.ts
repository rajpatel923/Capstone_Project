export async function clearLocalToken(): Promise<void> {
  await fetch("/api/auth/logout", { method: "POST" }).catch(() => {})
}
