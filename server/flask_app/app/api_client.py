"""Bounded GET-only client for the inspected ASP.NET Core contract."""
import json
import math
import re
import socket
from http.client import HTTPException as TransportError
from urllib.error import HTTPError, URLError
from urllib.parse import urlsplit
from urllib.request import HTTPRedirectHandler, ProxyHandler, Request, build_opener

from .validation import ApiError


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, request, file, code, message, headers, url):
        return None


class ApiClient:
    JSON_LIMIT = 2 * 1024 * 1024
    IMAGE_LIMIT = 10 * 1024 * 1024
    ERROR_MESSAGES = {
        "NO_INSPECTIONS": "아직 저장된 검사 회차가 없습니다.",
        "PASSAGE_NOT_FOUND": "해당 검사 회차가 없습니다.",
        "IMAGE_NOT_AVAILABLE": "이미지 파일이 준비되지 않았습니다.",
        "DATABASE_UNAVAILABLE": "API 서버의 DB 연결·권한·테이블 상태를 확인해 주세요.",
        "INVALID_PASSAGE_ID": "회차 번호는 양의 정수여야 합니다.",
        "INVALID_RESULT_ID": "검사 결과 번호는 양의 정수여야 합니다.",
    }

    def __init__(self, base_url, timeout=5, web_port=5001):
        try:
            parts = urlsplit(base_url)
            port = parts.port if parts.port is not None else (443 if parts.scheme == "https" else 80)
            web_port = int(web_port)
            valid = (parts.scheme in ("http", "https") and parts.hostname
                     and not parts.username and not parts.password and not parts.query
                     and not parts.fragment and parts.path in ("", "/") and 1 <= port <= 65535)
            timeout = float(timeout)
            if not valid or not 1 <= web_port <= 65535 or not math.isfinite(timeout) or not 0.1 <= timeout <= 30:
                raise ValueError
            if parts.hostname.lower() in ("localhost", "127.0.0.1", "::1", "0.0.0.0") and port == web_port:
                raise ValueError
        except (ValueError, TypeError, AttributeError):
            raise ValueError("API_BASE_URL must be an HTTP(S) origin on a different port; timeout must be 0.1..30 seconds.") from None
        self.base_url = base_url.rstrip("/")
        self.timeout = timeout
        self.opener = build_opener(ProxyHandler({}), NoRedirect())

    def _request(self, path, limit, accept):
        if not path.startswith("/api/v1/") or "?" in path or "#" in path:
            raise ValueError("Only fixed API paths are supported.")
        request = Request(self.base_url + path, headers={"Accept": accept}, method="GET")
        try:
            with self.opener.open(request, timeout=self.timeout) as response:
                content = response.read(limit + 1)
                if len(content) > limit:
                    raise ApiError("API 응답이 허용 크기를 초과했습니다.", 502, "API_BAD_RESPONSE")
                return content, response.headers.get_content_type()
        except HTTPError as error:
            try:
                body = json.loads(error.read(65536))
                code = body.get("code") if isinstance(body, dict) else None
                if not isinstance(code, str):
                    code = None
            except (ValueError, UnicodeError):
                code = None
            finally:
                error.close()
            if error.code in (400, 404) and code in self.ERROR_MESSAGES:
                raise ApiError(self.ERROR_MESSAGES[code], error.code, code) from None
            if error.code in (401, 403):
                raise ApiError("API 서버의 접근 권한을 확인해 주세요.", error.code, "API_ACCESS_DENIED") from None
            if error.code == 503:
                raise ApiError(self.ERROR_MESSAGES["DATABASE_UNAVAILABLE"], 503, "DATABASE_UNAVAILABLE") from None
            raise ApiError("API 응답 상태를 확인해 주세요.", 502, "API_BAD_RESPONSE") from None
        except (TimeoutError, socket.timeout):
            raise ApiError("API 서버 응답 시간이 초과됐습니다.", 504, "API_TIMEOUT") from None
        except URLError as error:
            if isinstance(error.reason, (TimeoutError, socket.timeout)):
                raise ApiError("API 서버 응답 시간이 초과됐습니다.", 504, "API_TIMEOUT") from None
            raise ApiError("API 서버에 연결할 수 없습니다. 서버 실행과 접속 주소를 확인해 주세요.", 503, "API_UNAVAILABLE") from None
        except (OSError, EOFError, TransportError):
            raise ApiError("API 응답을 받지 못했습니다.", 503, "API_UNAVAILABLE") from None

    def get_json(self, path):
        content, content_type = self._request(path, self.JSON_LIMIT, "application/json")
        try:
            if content_type != "application/json":
                raise ValueError
            value = json.loads(content)
            if not isinstance(value, dict):
                raise ValueError
            return value
        except (ValueError, UnicodeError):
            raise ApiError("API의 JSON 응답 형식을 확인해 주세요.", 502, "API_BAD_RESPONSE") from None

    def get_image(self, result_id):
        identifier(result_id)
        content, mime = self._request(f"/api/v1/mfc/images/{result_id}", self.IMAGE_LIMIT, "image/jpeg,image/png,image/bmp")
        signatures = {"image/jpeg": b"\xff\xd8\xff", "image/png": b"\x89PNG\r\n\x1a\n", "image/bmp": b"BM"}
        if mime not in signatures or not content.startswith(signatures[mime]):
            raise ApiError("지원하는 검사 이미지 응답이 아닙니다.", 502, "API_BAD_RESPONSE")
        return content, mime


def identifier(value):
    if type(value) is not int or not 1 <= value <= 2147483647:
        raise ApiError("회차·결과 번호는 1~2147483647의 정수여야 합니다.", 400, "INVALID_ID")
    return value


def bad_contract():
    raise ApiError("API의 검사 결과 형식이 현재 웹 계약과 다릅니다.", 502, "API_BAD_RESPONSE")


def validate_bundle(passage, view, expected_id=None):
    """Preserve raw results and the API's MFC interpretation, including retests."""
    try:
        pid = identifier(passage["passage_id"])
        identifier(passage["work_order_id"])
        if expected_id is not None and pid != expected_id:
            bad_contract()
        if view["data_source"] != "DATABASE" or view["passage_id"] != pid:
            bad_contract()
        component = "CAMERA_MODULE" if passage["component_type"] == "RASPBERRY_PI_CAMERA_MODULE" else passage["component_type"]
        if not isinstance(component, str) or not component or view["component_type"] != component:
            bad_contract()
        if passage["final_judgment"] not in (None, "OK", "NG", "UNDECIDABLE"):
            bad_contract()
        if view["final_judgment"] not in (None, "PASS", "DEFECT", "HOLD") or view["execution_status"] not in ("PENDING", "COMPLETED", "FAULT"):
            bad_contract()
        results, cameras = passage["results"], view["cameras"]
        if not isinstance(results, list) or not isinstance(cameras, list) or len(cameras) != 3:
            bad_contract()
        if {c["camera_role"] for c in cameras} != {"TOP", "LEFT", "RIGHT"}:
            bad_contract()
        result_ids = set()
        for result in results:
            rid = identifier(result["result_id"])
            if rid in result_ids or result["position"] not in ("TOP", "LEFT", "RIGHT") or result["judgment"] not in ("OK", "NG", "UNDECIDABLE"):
                bad_contract()
            result_ids.add(rid)
            if not isinstance(result["inspection_item"], str) or not isinstance(result["defects"], list):
                bad_contract()
            for defect in result["defects"]:
                identifier(defect["defect_id"])
                if not isinstance(defect["defect_type"], str):
                    bad_contract()
                if defect["pin_number"] is not None:
                    identifier(defect["pin_number"])
        for camera in cameras:
            if camera["status"] not in ("PASS", "DEFECT", "HOLD", "PENDING", "NOT_REQUIRED", "ERROR"):
                bad_contract()
            if not isinstance(camera["missing_pin_numbers"], list) or not isinstance(camera["defect_codes"], list):
                bad_contract()
            for pin in camera["missing_pin_numbers"]:
                identifier(pin)
            if not all(isinstance(code, str) for code in camera["defect_codes"]):
                bad_contract()
            camera["image_proxy_url"] = None
            if camera["image_url"] is not None:
                match = re.fullmatch(r"/api/v1/mfc/images/([1-9][0-9]*)", camera["image_url"])
                if not match:
                    bad_contract()
                rid = identifier(int(match[1]))
                matching = [r for r in results if r["position"] == camera["camera_role"]]
                if len(matching) != 1 or matching[0]["result_id"] != rid:
                    bad_contract()
                camera["image_proxy_url"] = f"/api/images/{rid}"
        return {"passage": passage, "display": view, "scope": "SINGLE_PASSAGE",
                "inspection_source_available": False, "discharge_confirmation_available": False}
    except (KeyError, TypeError, ValueError, ApiError) as error:
        if isinstance(error, ApiError) and error.code == "API_BAD_RESPONSE":
            raise
        bad_contract()
