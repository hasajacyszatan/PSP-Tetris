package main

import (
	// "fmt"
	"bufio"
	"encoding/binary"
	"io"
	"log"
	"net"
	"uuid"
)
type Player struct {
	Conn net.Conn
	Conn_id uuid.UUID
	Opponent *Player
}
var players []*Player
func newPlayer(polaczenie net.Conn) *Player {
    return &Player{
        Conn:       polaczenie,
        Conn_id:    uuid.New(),
        Opponent: nil,
    }
}
func main() {
	// players = make([]Player, 0)
	ln, err := net.Listen("tcp", ":53233")
	if err != nil {
		log.Fatal(err)
	}
	log.Println("serwer nasłuchuje na :53233")

	for {
		conn, err := ln.Accept()
		if err != nil {
			log.Println("accept:", err)
			continue
		}
		go handle(conn)
	}
}
func sendPacket(conn net.Conn, packetType byte, payload []byte) error {
    header := make([]byte, 3)
    header[0] = packetType
    binary.LittleEndian.PutUint16(header[1:3], uint16(len(payload)))
    if _, err := conn.Write(header); err != nil {
        return err
    }
    if len(payload) > 0 {
        if _, err := conn.Write(payload); err != nil {
            return err
        }
    }

    return nil
}
func removeDisconnectedPlayer(p *Player) {
    log.Println("usuwanie rozłączonego")

    opp := p.Opponent
    p.Opponent = nil

    if opp != nil {
        opp.Opponent = nil            // przeciwnik nie może dalej wskazywać na martwego gracza
        sendPacket(opp.Conn, 4, nil)  // opcjonalnie: powiadomienie (patrz niżej)
    }

    for i, play := range players {
        if play == p {
            players = append(players[:i], players[i+1:]...)
            break                     // i wychodzimy — dalej i tak przesuwa się indeks
        }
    }
}
func handle(conn net.Conn) {
	defer conn.Close()
	r := bufio.NewReader(conn)
	header := make([]byte, 3)
	newplayer := newPlayer(conn)
	defer removeDisconnectedPlayer(newplayer)
	for {
		if _, err := io.ReadFull(r, header); err != nil {
			if err != io.EOF {
				log.Println(conn.RemoteAddr(), "odczyt:", err)
			}
			return
		}

		packetType := header[0]
		size := int(binary.LittleEndian.Uint16(header[1:3]))

		payload := make([]byte, size)
		if _, err := io.ReadFull(r, payload); err != nil {
			log.Println(conn.RemoteAddr(), "dane:", err)
			return
		}
		if packetType == 1 || packetType == 2 || packetType == 3{
			if newplayer.Opponent != nil{
			sendPacket(newplayer.Opponent.Conn, packetType, payload)				
			}
		}
		if packetType == 4 {
			log.Println("ANNOUNCE od", conn.RemoteAddr())
			log.Println("połączony:", conn.RemoteAddr())
			for index, play := range players{
				if play.Opponent == nil {
					players[index].Opponent = newplayer
					newplayer.Opponent     = players[index]
					log.Println("SPAROWANY")
					sendPacket(players[index].Conn, 4, nil)
					sendPacket(players[index].Opponent.Conn, 4, nil)
				}
			}
			players = append(players, newplayer)
			log.Println("new player, ", newplayer.Conn_id.String())

		}
	}
}