# ESP32 Smart Parking API

## GET /data
Returns realtime parking information.

### Response Fields

| Field | Type | Description |
|------|------|-------------|
| deviceName | string | Device name |
| uptimeMs | long | Device uptime |
| wifiRSSI | int | WiFi RSSI |
| sensorOk | bool | Sensor health |
| distanceCm | float | Current distance |
| totalSlots | int | Total parking slots |
| currentCars | int | Cars inside |
| availableSlots | int | Remaining slots |
| parkingStatus | string | EMPTY / AVAILABLE / FULL / ERROR |
| gateStatus | string | IDLE / DETECTING / COOLDOWN / ERROR |
| lastEvent | string | CAR_IN / CAR_OUT / ENTRY_REJECTED / EXIT_IGNORED |
| totalCarsIn | int | Total entries |
| totalCarsOut | int | Total exits |
| rejectedEntries | int | Rejected entries |
| rgbStatus | string | RGB LED status |
| message | string | Human-readable status |

## Other Endpoints

- GET /health
- GET /config
- GET /reset
- GET /open
- GET /close
