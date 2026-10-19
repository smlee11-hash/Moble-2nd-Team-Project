import os

from waitress import serve

from app import create_app


if __name__ == "__main__":
    application = create_app()
    host = os.getenv("SERVER_HOST", "127.0.0.1")
    port = int(os.getenv("SERVER_PORT", "5000"))
    print(f"Web dashboard: http://{host}:{port}/", flush=True)
    print(f"Administrator monitor: http://{host}:{port}/operations", flush=True)
    print("All current example values are simulated. Press Ctrl+C to stop.", flush=True)
    serve(application, host=host, port=port, threads=4)
