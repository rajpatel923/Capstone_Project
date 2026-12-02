import { NextRequest, NextResponse } from "next/server"

const BACKEND_URL = process.env.BACKEND_API_URL ?? process.env.NEXT_PUBLIC_API_URL ?? "http://localhost:8000"

export async function POST(request: NextRequest) {
  const body = await request.json()
  const res = await fetch(`${BACKEND_URL}/auth/login`, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(body),
  })
  if (!res.ok) {
    const err = await res.json().catch(() => ({}))
    return NextResponse.json(err, { status: res.status })
  }
  const { access_token } = await res.json()
  const expireSeconds = parseInt(process.env.LOCAL_JWT_EXPIRE_MINUTES ?? "480") * 60
  const response = NextResponse.json({ ok: true })
  response.cookies.set("frzr_local_token", access_token, {
    httpOnly: true,
    secure: process.env.COOKIE_SECURE === "true",
    sameSite: "strict",
    path: "/",
    maxAge: expireSeconds,
  })
  return response
}
