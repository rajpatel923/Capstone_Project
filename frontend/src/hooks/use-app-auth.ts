"use client"

import { useCallback } from "react"
import { useAuth } from "@clerk/nextjs"
import { getLocalToken, clearLocalToken } from "@/lib/auth/local"
import { useRouter } from "next/navigation"

const IS_LOCAL = process.env.NEXT_PUBLIC_AUTH_MODE === "local"

export function useAppAuth() {
  const router = useRouter()
  const clerk = useAuth()

  // IS_LOCAL is a build constant. In local mode use [] so the returned
  // functions are never re-created even if Clerk retries with the placeholder
  // key and produces unstable references on each render.
  // eslint-disable-next-line react-hooks/exhaustive-deps
  const getToken = useCallback(
    (): Promise<string | null> =>
      IS_LOCAL ? Promise.resolve(getLocalToken()) : clerk.getToken(),
    IS_LOCAL ? [] : [clerk.getToken],
  )

  // eslint-disable-next-line react-hooks/exhaustive-deps
  const signOut = useCallback(async (): Promise<void> => {
    if (IS_LOCAL) {
      await clearLocalToken()
      router.push("/sign-in/local")
    } else {
      await clerk.signOut()
    }
  }, IS_LOCAL ? [] : [clerk.signOut, router])

  return { getToken, signOut }
}
