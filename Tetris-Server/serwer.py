#!/usr/bin/env python3
import selectors
import socket
import struct

HOST = '0.0.0.0'
PORT = 53233

PACKET_BOARD = 1
PACKET_ACTIVE_PIECE = 2
PACKET_CLEARED_LINES = 3
PACKET_ANNOUNCE = 4
BOARD_WIDTH = 10
BOARD_HEIGHT = 20

# Nagłówek: typ (1 bajt) + rozmiar danych (2 bajty, little-endian).
HEADER = struct.Struct('<BH')


class Client:
    def __init__(self, connection, address):
        self.connection = connection
        self.address = address
        self.in_buffer = bytearray()
        self.out_buffer = bytearray()

    def events(self):
        events = selectors.EVENT_READ
        if self.out_buffer:
            events |= selectors.EVENT_WRITE
        return events

def anounce():
    print("anons")
def handle_board(data):
    if len(data) != BOARD_WIDTH * BOARD_HEIGHT:
        print("Nieprawidłowy rozmiar planszy:", len(data))
        return

    print("\n--- BOARD ---")

    for y in range(BOARD_HEIGHT):
        row = data[y * BOARD_WIDTH:(y + 1) * BOARD_WIDTH]
        print(' '.join(str(cell) for cell in row))


def handle_active_piece(data):
    if len(data) != 4:
        print("Nieprawidłowy rozmiar aktywnego klocka:", len(data))
        return

    piece_type, rotation, x, y = struct.unpack('<BBbb', data)

    print("\n--- ACTIVE PIECE ---")
    print("Typ:", piece_type)
    print("Obrót:", rotation)
    print("X:", x)
    print("Y:", y)

def handle_lines_cleared(data):
    cleared_lines = struct.unpack('<B', data)[0]
    print("\n--- CLEARED_LINES ---")
    print(cleared_lines)

def handle_packet(packet_type, data):
    if packet_type == PACKET_BOARD:
        handle_board(data)

    elif packet_type == PACKET_ACTIVE_PIECE:
        handle_active_piece(data)
    elif packet_type == PACKET_CLEARED_LINES:
        handle_lines_cleared(data)
    elif packet_type ==  PACKET_ANNOUNCE:
        anounce()
    else:
        print("Nieznany typ pakietu:", packet_type)


def extract_packets(client):
    """Wyciąga z bufora wszystkie kompletne pakiety klienta."""
    packets = []

    while len(client.in_buffer) >= HEADER.size:
        packet_type, size = HEADER.unpack_from(client.in_buffer)
        total = HEADER.size + size

        if len(client.in_buffer) < total:
            break

        data = bytes(client.in_buffer[HEADER.size:total])
        del client.in_buffer[:total]
        packets.append((packet_type, data))

    return packets


def accept_client(selector, server):
    try:
        connection, address = server.accept()
    except BlockingIOError:
        return

    connection.setblocking(False)

    client = Client(connection, address)
    selector.register(connection, client.events(), client)

    print('Connected:', address, flush=True)


def close_client(selector, client):
    print('Disconnected:', client.address, flush=True)

    try:
        selector.unregister(client.connection)
    except (KeyError, ValueError):
        pass

    try:
        client.connection.close()
    except OSError:
        pass


def broadcast(selector, sender, packet_type, data):
    """Kolejkuje pakiet do wszystkich klientów poza nadawcą."""
    message = HEADER.pack(packet_type, len(data)) + data

    for key in list(selector.get_map().values()):
        client = key.data

        if client is None or client is sender:
            continue

        client.out_buffer.extend(message)

        try:
            selector.modify(client.connection, client.events(), client)
        except (KeyError, ValueError, OSError):
            pass


def client_count(selector):
    return sum(1 for key in selector.get_map().values() if key.data is not None)


def send_to_all(selector, packet_type, data):
    """Kolejkuje pakiet do wszystkich klientów, łącznie z nadawcą."""
    message = HEADER.pack(packet_type, len(data)) + data

    for key in list(selector.get_map().values()):
        client = key.data

        if client is None:
            continue

        client.out_buffer.extend(message)

        try:
            selector.modify(client.connection, client.events(), client)
        except (KeyError, ValueError, OSError):
            pass


def read_client(selector, client):
    try:
        chunk = client.connection.recv(4096)
    except BlockingIOError:
        return
    except OSError:
        close_client(selector, client)
        return

    if not chunk:
        close_client(selector, client)
        return

    client.in_buffer.extend(chunk)

    for packet_type, data in extract_packets(client):
        handle_packet(packet_type, data)

        if packet_type == PACKET_ANNOUNCE:
            # Klient pyta, czy jest z kim grać. Odpowiadamy dopiero, gdy
            # w pokoju są co najmniej dwie osoby — i wysyłamy do obu.
            if client_count(selector) >= 2:
                send_to_all(selector, packet_type, data)
        else:
            broadcast(selector, client, packet_type, data)


def write_client(selector, client):
    if not client.out_buffer:
        try:
            selector.modify(client.connection, selectors.EVENT_READ, client)
        except (KeyError, ValueError, OSError):
            pass
        return

    try:
        sent = client.connection.send(client.out_buffer)
    except BlockingIOError:
        return
    except OSError:
        close_client(selector, client)
        return

    del client.out_buffer[:sent]

    if not client.out_buffer:
        try:
            selector.modify(client.connection, selectors.EVENT_READ, client)
        except (KeyError, ValueError, OSError):
            pass


def main():
    selector = selectors.DefaultSelector()

    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, PORT))
    server.listen()
    server.setblocking(False)

    selector.register(server, selectors.EVENT_READ, None)

    print('Server started (Ctrl+C to stop)', flush=True)

    try:
        while True:
            for key, mask in selector.select(timeout=0.5):
                if key.data is None:
                    accept_client(selector, key.fileobj)
                    continue

                client = key.data

                if mask & selectors.EVENT_READ:
                    read_client(selector, client)

                if mask & selectors.EVENT_WRITE and client.connection.fileno() != -1:
                    write_client(selector, client)

    except KeyboardInterrupt:
        print('\nServer stopped (Ctrl+C)', flush=True)

    finally:
        for key in list(selector.get_map().values()):
            try:
                key.fileobj.close()
            except OSError:
                pass

        selector.close()


if __name__ == '__main__':
    main()
