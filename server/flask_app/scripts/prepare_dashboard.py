"""업무 테이블 9개를 확인한다. 기존 데이터·샘플은 수정하지 않는다."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from sqlalchemy import func

from app import create_app
from app.extensions import db
from app.schema import BUSINESS_TABLES, initialize_schema


def main():
    app = create_app()
    with app.app_context():
        print("Schema:", initialize_schema())
        counts = {name: db.session.scalar(db.select(func.count()).select_from(db.metadata.tables[name]))
                  for name in BUSINESS_TABLES}
        print("Preserved row counts:", counts)
        print("No demo data was added, replaced or deleted.")
        print("Dashboard: http://127.0.0.1:5000/")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
