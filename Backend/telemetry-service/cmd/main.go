package main

import (
	"bytes"
	"database/sql"
	"encoding/binary"
	"fmt"
	"log"
	"os"
	"os/signal"
	"syscall"
	"time"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	_ "github.com/lib/pq"
)

type SensorPacket struct {
	Type      uint32
	Value     float32
	Timestamp uint32
}

var db *sql.DB

func main() {
	fmt.Println("Starting Telemetry Service...")

	// 1. Подключение к TimescaleDB (взяли данные из docker-compose)
	connStr := "postgres://admin:secret_pass@127.0.0.1:5432/telemetry?sslmode=disable"
	var err error
	db, err = sql.Open("postgres", connStr)
	if err != nil {
		log.Fatal("Failed to open DB:", err)
	}
	defer db.Close()

	if err = db.Ping(); err != nil {
		log.Fatal("Failed to connect to DB:", err)
	}
	fmt.Println("Connected to TimescaleDB!")

	// 2. Создание таблицы и гипертаблицы (выполнится один раз)
	initDB()

	// 3. Настройка MQTT клиента
	opts := mqtt.NewClientOptions()
	opts.AddBroker("tcp://localhost:1883") // Укажи тут IP своего Raspberry Pi/брокера
	opts.SetClientID("go_telemetry_service")
	opts.SetDefaultPublishHandler(messageHandler)

	client := mqtt.NewClient(opts)
	if token := client.Connect(); token.Wait() && token.Error() != nil {
		log.Fatal("MQTT Connection error:", token.Error())
	}
	fmt.Println("Connected to MQTT Broker!")

	// 4. Подписываемся на наш топик с сырыми байтами
	topic := "sensor/room/raw"
	if token := client.Subscribe(topic, 0, nil); token.Wait() && token.Error() != nil {
		log.Fatal("Failed to subscribe:", token.Error())
	}
	fmt.Printf("Subscribed to topic: %s\n", topic)

	// Изящное завершение (Graceful Shutdown)
	quit := make(chan os.Signal, 1)
	signal.Notify(quit, syscall.SIGINT, syscall.SIGTERM)
	<-quit

	fmt.Println("\nShutting down service...")
	client.Disconnect(250)
}

// Обработчик входящих MQTT-сообщений
func messageHandler(client mqtt.Client, msg mqtt.Message) {
	payload := msg.Payload()

	// Наша структура в C++ весит ровно 12 байт (3 поля по 32 бита). Защита от мусора.
	if len(payload) != 12 {
		log.Printf("Warning: Received invalid packet size: %d bytes\n", len(payload))
		return
	}

	// Читаем сырые байты в Go-структуру
	var pkt SensorPacket
	buf := bytes.NewReader(payload)
	err := binary.Read(buf, binary.LittleEndian, &pkt)
	if err != nil {
		log.Println("Error decoding binary payload:", err)
		return
	}

	log.Printf("Received raw data -> Type: %d, Value: %.2f, RTOS Tick: %d\n", pkt.Type, pkt.Value, pkt.Timestamp)

	// Пишем в TimescaleDB. Время берем серверное (time.Now()), так как на ESP32 нет RTC часов с реальным временем
	query := `INSERT INTO sensor_data (time, sensor_type, value, rtos_tick) VALUES ($1, $2, $3, $4)`
	_, err = db.Exec(query, time.Now(), pkt.Type, pkt.Value, pkt.Timestamp)
	if err != nil {
		log.Println("Error inserting into DB:", err)
	}
}

// Функция подготовки схемы БД (TimescaleDB)
func initDB() {
	query := `
	CREATE TABLE IF NOT EXISTS sensor_data (
		time TIMESTAMPTZ NOT NULL,
		sensor_type INTEGER NOT NULL,
		value DOUBLE PRECISION NOT NULL,
		rtos_tick INTEGER NOT NULL
	);
	-- Создаем гипертаблицу TimescaleDB (если она еще не создана)
	SELECT create_hypertable('sensor_data', 'time', if_not_exists => TRUE);
	`
	_, err := db.Exec(query)
	if err != nil {
		log.Fatal("Failed to initialize database schema:", err)
	}
}