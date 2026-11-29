"use client"

import { useAuth } from "@clerk/nextjs"
import { getLocalToken, clearLocalToken } from "@/lib/auth/local"
import { useRouter } from "next/navigation"

const IS_LOCAL = process.env.NEXT_PUBLIC_AUTH_MODE === "local"

export function useAppAuth() {
  const router = useRouter()
  // Always call useAuth() to satisfy React's rules of hooks — it's a no-op
  // when ClerkProvider has a placeholder key (local mode).
  const clerk = useAuth()

  if (IS_LOCAL) {
    return {
      getToken: async (): Promise<string | null> => getLocalToken(),
      signOut: async (): Promise<void> => { await clearLocalToken(); router.push("/sign-in/local") },
    }
  }

  return {
    getToken: () => clerk.getToken(),
    signOut: async (): Promise<void> => { await clerk.signOut() },
  }
}
