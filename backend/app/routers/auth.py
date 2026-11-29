import hmac as hmac_mod

from fastapi import APIRouter, HTTPException, Request, status
from pydantic import BaseModel
from app.core.config import settings
from app.core.rate_limit import limiter
from app.core.security import create_local_access_token, verify_local_password

router = APIRouter(prefix="/auth", tags=["auth"])


class LoginRequest(BaseModel):
    username: str
    password: str


class TokenResponse(BaseModel):
    access_token: str
    token_type: str = "bearer"


@router.post("/login", response_model=TokenResponse)
@limiter.limit(f"{settings.rate_limit_per_minute}/minute")
async def local_login(body: LoginRequest, request: Request):
    """Local-mode only: exchange username/password for a signed JWT."""
    username_ok = hmac_mod.compare_digest(body.username, settings.local_admin_username)
    password_ok = verify_local_password(body.password)  # always called for consistent timing
    if not username_ok or not password_ok:
        raise HTTPException(status_code=status.HTTP_401_UNAUTHORIZED, detail="Invalid credentials")
    return TokenResponse(access_token=create_local_access_token(subject=body.username))
