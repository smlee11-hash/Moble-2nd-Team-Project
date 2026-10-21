"""Web routes call only implemented ASP.NET Core read endpoints."""
from flask import Blueprint, Response, abort, current_app, jsonify, redirect, render_template, request, url_for
from werkzeug.exceptions import MethodNotAllowed

from .api_client import bad_contract, identifier, validate_bundle
from .validation import ApiError

web = Blueprint("api_web", __name__)
PAGES = {"overview": "검사 현황", "operations": "공정 모니터링", "inspections": "검사 이력",
         "analytics": "불량 분석", "alerts": "알림·조치", "equipment": "설비 이벤트", "criteria": "검사 기준"}
PENDING = {
    "operations": "공정·온습도·모터·센서 상태를 제공하는 API가 준비되면 연결합니다.",
    "analytics": "전체 회차·불량 통계 API가 준비되면 연결합니다. 단일 회차를 전체 통계로 집계하지 않습니다.",
    "alerts": "알림 조회·조치 저장 API가 준비되면 연결합니다.",
    "equipment": "설비 이벤트 목록 API가 준비되면 연결합니다.",
    "criteria": "검사 기준·규칙 조회 API가 준비되면 연결합니다.",
}


def client():
    return current_app.extensions["inspection_api"]


@web.get("/")
@web.get("/<any(operations,inspections,analytics,alerts,equipment,criteria):page>")
def page(page="overview"):
    if page == "inspections" and request.args.get("passage_id"):
        value = request.args["passage_id"]
        if len(value) > 10 or not value.isascii() or not value.isdecimal() or not 1 <= int(value) <= 2147483647:
            abort(400)
        return redirect(url_for("api_web.detail", passage_id=int(value)))
    return render_page(page, history=page == "inspections")


def render_page(page, history=False, detail_id=None, preview=False):
    return render_template("api_dashboard.html", page=page, pages=PAGES, pending=PENDING.get(page),
                           history=history, detail_id=detail_id, preview=preview,
                           preview_enabled=current_app.config["UI_PREVIEW_ENABLED"],
                           title="검사 상세" if detail_id is not None else PAGES[page])


@web.get("/inspections/<int:passage_id>")
def detail(passage_id):
    identifier(passage_id)
    return render_page("inspections", detail_id=passage_id)


def require_preview():
    if not current_app.config["UI_PREVIEW_ENABLED"]:
        abort(404)


@web.get("/preview/inspections")
def preview_history():
    require_preview()
    return render_page("inspections", history=True, preview=True)


@web.get("/preview/inspections/<int:passage_id>")
def preview_detail(passage_id):
    require_preview()
    identifier(passage_id)
    return render_page("inspections", detail_id=passage_id, preview=True)


@web.get("/preview/data")
def preview_data():
    require_preview()
    from .preview_data import records
    return jsonify(data={"source": "UI_PREVIEW", "persisted": False, "records": records()})


@web.get("/preview/inspections.csv")
def preview_csv():
    require_preview()
    from .history_export import parse_day, preview_day_csv
    from .preview_data import records
    from .validation import ApiError
    if set(request.args) != {"date"} or len(request.args.getlist("date")) != 1:
        raise ApiError("내보낼 날짜 하나를 YYYY-MM-DD 형식으로 선택하세요.", 400, "INVALID_EXPORT_DATE")
    try:
        day = parse_day(request.args["date"])
    except ValueError:
        raise ApiError("유효한 날짜를 YYYY-MM-DD 형식으로 선택하세요.", 400, "INVALID_EXPORT_DATE") from None
    content = preview_day_csv(records(), day)
    if content is None:
        raise ApiError("선택한 날짜에 가상 검사 이력이 없습니다.", 404, "NO_PREVIEW_INSPECTIONS")
    response = Response(content, content_type="text/csv; charset=utf-8")
    response.headers.set("Content-Disposition", "attachment", filename=f"inspection_history_{day.isoformat()}_UI_PREVIEW.csv")
    return response


@web.get("/api/health")
def health():
    return jsonify(data={"status": "ok", "service": "flask-web", "mode": "ASP_NET_CORE_API", "database_access": False})


def check_api():
    result = client().get_json("/api/v1/health")
    if result.get("status") != "RUNNING" or result.get("service") != "manufacturing-server":
        bad_contract()
    return result


def check_database():
    result = client().get_json("/api/v1/database/health")
    if result.get("status") != "CONNECTED" or result.get("engine") != "mysql":
        bad_contract()
    return result


@web.get("/api/ready")
def ready():
    result = check_database()
    return jsonify(data={"database": "connected", "checked_by": "ASP_NET_CORE_API", "read_connection_only": True,
                         "schema_verified": result.get("schema_verified", False),
                         "ready_for_inspections": result.get("ready_for_inspections", False)})


@web.get("/api/dashboard/connection")
def connection():
    def checked(callback):
        try:
            return {"ok": True, "data": callback()}
        except ApiError as error:
            return {"ok": False, "http_status": error.status, "error": {"code": error.code, "message": error.message}}
    return jsonify(data={"api": checked(check_api), "database": checked(check_database), "mode": "READ_ONLY"})


def bundle(passage_id=None):
    if passage_id is not None:
        identifier(passage_id)
    path = "/api/v1/mfc/inspections/" + ("latest" if passage_id is None else str(passage_id))
    view = client().get_json(path)
    pid = view.get("passage_id")
    if type(pid) is not int or not 1 <= pid <= 2147483647 or view.get("data_source") != "DATABASE":
        bad_contract()
    if passage_id is not None and pid != passage_id:
        bad_contract()
    passage = client().get_json(f"/api/v1/passages/{pid}")
    return jsonify(data=validate_bundle(passage, view, expected_id=pid))


@web.get("/api/dashboard/passages/latest")
def latest():
    return bundle()


@web.get("/api/dashboard/passages/<int:passage_id>")
def passage(passage_id):
    return bundle(passage_id)


@web.get("/api/images/<int:result_id>")
def image(result_id):
    content, mime = client().get_image(result_id)
    return Response(content, content_type=mime)


@web.route("/api/<path:unused>", methods=["POST", "PUT", "PATCH", "DELETE"])
def reject_writes(unused):
    raise MethodNotAllowed(valid_methods=["GET"])


@web.get("/api/dashboard/snapshot")
@web.get("/api/dashboard/operations")
@web.get("/api/dashboard/export.csv")
@web.get("/api/catalog")
@web.get("/api/alert-rules")
@web.get("/api/alerts")
@web.get("/api/equipment-events")
def pending_api():
    raise ApiError("이 기능에 필요한 ASP.NET Core API가 아직 제공되지 않았습니다.", 501, "API_CAPABILITY_PENDING")
