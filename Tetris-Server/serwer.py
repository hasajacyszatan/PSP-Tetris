#!/usr/bin/env python3
# Prosty serwer TCP. Ctrl+C zamyka gniazda i kończy proces.
import socket

HOST = '0.0.0.0'
PORT = 53233
TIMEOUT = 0.5  # dzięki temu Ctrl+C jest obsługiwany nawet w trakcie accept()/recv()


def main():
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, PORT))
    server.listen(5)
    server.settimeout(TIMEOUT)

    clients = []
    print('server started (Ctrl+C to stop)', flush=True)

    try:
        while True:
            # Czekanie na nowe połączenie — przerywane co TIMEOUT sekund,
            # żeby KeyboardInterrupt mógł zostać obsłużony.
            try:
                connection, address = server.accept()
            except socket.timeout:
                continue

            clients.append(connection)
            connection.settimeout(TIMEOUT)
            print('connected:', address, flush=True)

            # Iteracja po wiadomościach na tym samym połączeniu.
            try:
                while True:
                    try:
                        buf = connection.recv(1024)
                    except socket.timeout:
                        continue
                    if not buf:
                        break
                    print(buf, flush=True)
                    connection.sendall(buf)
            except (ConnectionResetError, BrokenPipeError, OSError):
                pass  # klient rozłączył się w trakcie
            finally:
                try:
                    connection.close()
                except OSError:
                    pass
                if connection in clients:
                    clients.remove(connection)
    except KeyboardInterrupt:
        print('\nserver stopped (Ctrl+C)', flush=True)
    finally:
        for connection in clients:
            try:
                connection.close()
            except OSError:
                pass
        try:
            server.close()
        except OSError:
            pass


if __name__ == '__main__':
    main()
