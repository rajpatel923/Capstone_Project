import os
from pathlib import Path
from typing import Literal

from pydantic import model_validator
from pydantic_settings import BaseSettings, SettingsConfigDict

# Try root-level .env first so a single file at the repo root works for everything.
# Falls back to a local .env in case the backend is run in isolation.
_root_env = str(Path(__file__).parent.parent.parent.parent / ".env")


class Settings(BaseSettings):
    model_config = SettingsConfigDict(
        env_file=[_root_env, ".env"],
        env_file_encoding="utf-8",
        extra="ignore",
    )

    database_url: str = "postgresql+asyncpg://postgres:postgres@localhost:5432/fridge_dev"
    clerk_secret_key: str = ""
    clerk_publishable_key: str = ""
    clerk_jwt_key: str = ""  # optional PEM public key for offline JWT verification (no JWKS network call)

    # Local auth (used when auth_mode="local")
    auth_mode: Literal["clerk", "local"] = "clerk"
    local_admin_username: str = ""
    local_admin_password_hash: str = ""    # bcrypt hash of admin password
    local_jwt_secret: str = ""             # random 32-byte hex string
    local_jwt_expire_minutes: int = 480    # 8 hours

    totp_encryption_key: str = ""  # Fernet 32-byte base64
    range_webhook_secret: str = ""
    rate_limit_per_minute: int = 10
    cors_origins: list[str] = ["http://localhost:3000"]
    credit_conversion_rate: int = 10  # points // rate = credits

    smtp_host: str = ""
    smtp_port: int = 587
    smtp_username: str = ""
    smtp_password: str = ""
    smtp_starttls: bool = True
    smtp_from: str = ""
    smtp_from_name: str = "FRZR BURN"

    range_site_url: str = "http://localhost:5050"

    @model_validator(mode="after")
    def _check_required_secrets(self) -> "Settings":
        if os.getenv("SKIP_SECRET_VALIDATION"):
            return self
        if self.auth_mode == "clerk":
            if not self.clerk_secret_key:
                raise ValueError("CLERK_SECRET_KEY is required when AUTH_MODE=clerk")
        elif self.auth_mode == "local":
            if not self.local_admin_username:
                raise ValueError("LOCAL_ADMIN_USERNAME is required when AUTH_MODE=local")
            if not self.local_admin_password_hash:
                raise ValueError("LOCAL_ADMIN_PASSWORD_HASH is required when AUTH_MODE=local")
            if not self.local_jwt_secret:
                raise ValueError("LOCAL_JWT_SECRET is required when AUTH_MODE=local")
        if not self.totp_encryption_key:
            raise ValueError("TOTP_ENCRYPTION_KEY is required")
        if not self.range_webhook_secret:
            raise ValueError("RANGE_WEBHOOK_SECRET is required")
        return self


settings = Settings()
