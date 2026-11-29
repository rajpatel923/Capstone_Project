import { currentUser } from "@clerk/nextjs/server"
import { redirect } from "next/navigation"
import { cookies } from "next/headers"
import { Sidebar } from "@/components/dashboard/sidebar"

const IS_LOCAL = process.env.NEXT_PUBLIC_AUTH_MODE === "local"

export default async function AdminLayout({ children }: LayoutProps<"/">) {
  if (IS_LOCAL) {
    const cookieStore = await cookies()
    const token = cookieStore.get("frzr_local_token")?.value
    if (!token) redirect("/sign-in/local")
  } else {
    const user = await currentUser()
    if (!user) redirect("/sign-in")
    if ((user.publicMetadata as { role?: string }).role !== "admin") {
      redirect("/sign-in?error=not-admin")
    }
  }

  return (
    <div className="flex h-screen overflow-hidden">
      <Sidebar />
      <main className="flex-1 overflow-y-auto bg-zinc-50 p-6">{children}</main>
    </div>
  )
}
