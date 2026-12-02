import { NextRequest, NextResponse } from "next/server"
import { cookies } from "next/headers"

const BACKEND_URL = (
  process.env.BACKEND_API_URL ??
  process.env.NEXT_PUBLIC_API_URL ??
  "http://localhost:8000"
).replace(/\/$/, "")

type Ctx = { params: Promise<{ slug: string[] }> }

async function handler(request: NextRequest, { params }: Ctx) {
  const { slug } = await params
  const path = "/" + slug.join("/")

  const cookieStore = await cookies()
  const token = cookieStore.get("frzr_local_token")?.value
  if (!token) {
    return NextResponse.json({ detail: "Unauthorized" }, { status: 401 })
  }

  const targetUrl = new URL(BACKEND_URL + path)
  request.nextUrl.searchParams.forEach((value, key) => {
    targetUrl.searchParams.set(key, value)
  })

  const isBodyMethod = !["GET", "HEAD"].includes(request.method)
  const body = isBodyMethod ? await request.text() : undefined

  const res = await fetch(targetUrl.toString(), {
    method: request.method,
    headers: {
      "Content-Type": "application/json",
      Authorization: `Bearer ${token}`,
    },
    ...(body !== undefined ? { body } : {}),
  })

  if (res.status === 204) {
    return new NextResponse(null, { status: 204 })
  }

  const responseText = await res.text()
  return new NextResponse(responseText, {
    status: res.status,
    headers: {
      "Content-Type": res.headers.get("Content-Type") ?? "application/json",
    },
  })
}

export const GET = handler
export const POST = handler
export const PUT = handler
export const PATCH = handler
export const DELETE = handler
