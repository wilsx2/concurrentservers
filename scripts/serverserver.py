import socket
import subprocess

HOST = "0.0.0.0" # Any
PORT = 5555 # Arbitrary

def main():
    current_server = None

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server_socket:
        server_socket.bind((HOST, PORT))
        server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server_socket.listen(1)
        print(f"Began listening {HOST}:{PORT}")
        while True:
            conn, addr = server_socket.accept()
            print(f"Connected to {addr}")
            with conn:
                data = conn.recv(32)
                if not data:
                    print(f"Received no data, disconnecting")
                    break
                requested_server_name = data.decode()

                print(f"Received request to run '{requested_server_name}'")

                try:
                    new_server = subprocess.Popen(f"build/{requested_server_name}")
                    if current_server:
                        current_server.kill()
                        print(f"Previous server killed")
                    current_server = new_server
                    server_socket.sendall(b"SUCCESS")
                    print(f"Request fulfilled")
                except Exception as e:
                    print(f"Failed to run: {e}")
                    server_socket.sendall(f"ERROR {e}".encode())

if __name__ == "__main__":
    main()