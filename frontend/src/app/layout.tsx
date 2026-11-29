import type { Metadata } from "next";
import { Geist, Geist_Mono } from "next/font/google";
import { ClerkProvider } from "@clerk/nextjs";
import { Toaster } from "@/components/ui/sonner";
import "./globals.css";

const geistSans = Geist({
  variable: "--font-geist-sans",
  subsets: ["latin"],
});

const geistMono = Geist_Mono({
  variable: "--font-geist-mono",
  subsets: ["latin"],
});

const IS_LOCAL = process.env.NEXT_PUBLIC_AUTH_MODE === "local"

export const metadata: Metadata = {
  title: "FRZR BURN — Admin",
  description: "FRZR BURN CTF admin dashboard",
};

export default function RootLayout({ children }: LayoutProps<"/">) {
  return (
    <ClerkProvider
      publishableKey={
        IS_LOCAL
          ? (process.env.NEXT_PUBLIC_CLERK_PUBLISHABLE_KEY ?? "pk_placeholder")
          : process.env.NEXT_PUBLIC_CLERK_PUBLISHABLE_KEY
      }
    >
      <html
        lang="en"
        className={`${geistSans.variable} ${geistMono.variable} h-full antialiased`}
      >
        <body className="min-h-full">
          {children}
          <Toaster richColors position="top-right" />
        </body>
      </html>
    </ClerkProvider>
  );
}
