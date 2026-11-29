import { clerkMiddleware } from "@clerk/nextjs/server"
import { NextResponse, type NextRequest } from "next/server"

const IS_LOCAL = process.env.NEXT_PUBLIC_AUTH_MODE === "local"

function localAuthProxy(request: NextRequest) {
  const { pathname } = request.nextUrl
  const isPublic =
    pathname.startsWith("/sign-in") ||
    pathname.startsWith("/api/") ||
    pathname.startsWith("/_next") ||
    pathname.includes(".")
  if (!isPublic) {
    const cookie = request.cookies.get("frzr_local_token")
    if (!cookie?.value) {
      return NextResponse.redirect(new URL("/sign-in/local", request.url))
    }
  }
  return NextResponse.next()
}

export const proxy = IS_LOCAL ? localAuthProxy : clerkMiddleware()

export const config = {
  matcher: [
    "/((?!_next/static|_next/image|favicon.ico|.*\\.(?:svg|png|jpg|jpeg|gif|webp)$).*)",
  ],
}
