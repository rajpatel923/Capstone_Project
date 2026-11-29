import hashlib
import hmac
from datetime import datetime, timezone

import pyotp
from clerk_backend_api import Clerk
from clerk_backend_api.security.types import AuthenticateRequestOptions, Requestish
from cryptography.fernet import Fernet

from app.core.config import settings

# ---------------------------------------------------------------------------
# Clerk client (lazy singleton)
# ---------------------------------------------------------------------------

_clerk_instance: "Clerk | None" = None

def _get_clerk() -> "Clerk":
    global _clerk_instance
    if _clerk_instance is None:
        _clerk_instance = Clerk(bearer_auth=settings.clerk_secret_key)
    return _clerk_instance


def authenticate_clerk_request(request: Requestish) -> str:
    """Verify a Clerk session JWT; return Clerk user_id."""
    payload = get_clerk_payload(request)
    return payload["sub"]


def get_clerk_payload(request: Requestish) -> dict:
    """Verify a Clerk session JWT; return the full decoded payload."""
    opts = AuthenticateRequestOptions(
        authorized_parties=settings.cors_origins,
        jwt_key=settings.clerk_jwt_key or None,
    )
    state = _get_clerk().authenticate_request(request, opts)
    if not state.is_signed_in:
        raise ValueError("Request is not signed in")
    return state.payload


def get_clerk_user_role(user_id: str) -> str | None:
    """Fetch publicMetadata.role for a user via the Clerk backend API."""
    user = _get_clerk().users.get(user_id=user_id)
    return (user.public_metadata or {}).get("role")


# ---------------------------------------------------------------------------
# TOTP
# ---------------------------------------------------------------------------

def generate_totp_secret() -> str:
    return pyotp.random_base32()


TOTP_INTERVAL = 60  # seconds per code window


def get_provisioning_uri(secret: str, member_id: str, issuer: str = "CTF Fridge") -> str:
    return pyotp.TOTP(secret, interval=TOTP_INTERVAL).provisioning_uri(name=member_id, issuer_name=issuer)


def verify_totp(encrypted_secret: str, code: str) -> bool:
    secret = decrypt_totp_secret(encrypted_secret)
    totp = pyotp.TOTP(secret, interval=TOTP_INTERVAL)
    return totp.verify(code, valid_window=1)


# ---------------------------------------------------------------------------
# Fernet encryption for TOTP secrets
# ---------------------------------------------------------------------------

def _fernet() -> Fernet:
    return Fernet(settings.totp_encryption_key.encode())


def encrypt_totp_secret(plaintext: str) -> str:
    return _fernet().encrypt(plaintext.encode()).decode()


def decrypt_totp_secret(ciphertext: str) -> str:
    return _fernet().decrypt(ciphertext.encode()).decode()


# ---------------------------------------------------------------------------
# HMAC webhook signature verification
# ---------------------------------------------------------------------------

def verify_hmac_signature(body: bytes, signature_header: str, secret: str) -> bool:
    expected = hmac.new(secret.encode(), body, hashlib.sha256).hexdigest()
    provided = signature_header.removeprefix("sha256=")
    return hmac.compare_digest(expected, provided)


# ---------------------------------------------------------------------------
# Device API key
# ---------------------------------------------------------------------------

def hash_api_key(raw_key: str) -> str:
    return hashlib.sha256(raw_key.encode()).hexdigest()


# ---------------------------------------------------------------------------
# Local JWT (used when AUTH_MODE=local)
# ---------------------------------------------------------------------------

def create_local_access_token(subject: str) -> str:
    """Issue a signed JWT for the local admin."""
    import jwt as pyjwt
    from datetime import timedelta
    expire = datetime.now(timezone.utc) + timedelta(minutes=settings.local_jwt_expire_minutes)
    payload = {"sub": subject, "exp": expire, "role": "admin"}
    return pyjwt.encode(payload, settings.local_jwt_secret, algorithm="HS256")


def verify_local_token(token: str) -> dict:
    """Decode and verify a local JWT. Raises ValueError on failure."""
    import jwt as pyjwt
    try:
        return pyjwt.decode(token, settings.local_jwt_secret, algorithms=["HS256"])
    except pyjwt.InvalidTokenError as exc:
        raise ValueError(f"Invalid local JWT: {exc}") from exc


def verify_local_password(plain: str) -> bool:
    """Compare plain password against the stored bcrypt hash."""
    from passlib.context import CryptContext
    return CryptContext(schemes=["bcrypt"], deprecated="auto").verify(
        plain, settings.local_admin_password_hash
    )
