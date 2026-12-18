import json
import unittest
from types import SimpleNamespace
from uuid import UUID, uuid4
from unittest.mock import Mock, patch

from fastapi import HTTPException

from app.core.config import settings
from app.iot.serial_ingest import SerialSensorReader
from app.routes.sensor_readingsRoute import create_iot_sensor_reading
from app.schemas.sensor_readingsSchema import SensorReadingCreate


class IoTSensorReadingRouteTests(unittest.TestCase):
    def setUp(self) -> None:
        self.db = Mock()
        self.db.query.return_value.filter.return_value.first.return_value = object()
        self.plant_id = uuid4()

    def create_reading(self, plant_id: UUID | None = None) -> SensorReadingCreate:
        return SensorReadingCreate(
            plant_id=plant_id or self.plant_id,
            temperature=23.4,
            humidity=62.5,
            water_temperature=20.8,
            water_level=85.0,
            ph=6.1,
            tds=720.0,
            light=14500.0,
        )

    def test_device_reading_is_saved_for_configured_plant(self) -> None:
        device_key = "test-device-secret"
        saved_reading = SimpleNamespace(
            id=1,
            plant_id=self.plant_id,
            temperature=23.4,
            tds=720.0,
        )
        with (
            patch.object(settings, "IOT_DEVICE_API_KEY", device_key),
            patch.object(settings, "IOT_DEVICE_PLANT_ID", self.plant_id),
            patch(
                "app.services.sensor_readingsService.SensorReading",
                return_value=saved_reading,
            ),
        ):
            reading = create_iot_sensor_reading(
                self.create_reading(),
                self.db,
                x_device_api_key=device_key,
            )

        self.assertIs(reading, saved_reading)
        self.db.add.assert_called_once_with(saved_reading)
        self.assertEqual(saved_reading.plant_id, self.plant_id)
        self.assertEqual(saved_reading.temperature, 23.4)
        self.assertEqual(saved_reading.tds, 720.0)
        self.db.commit.assert_called_once()
        self.db.refresh.assert_called_once_with(saved_reading)

    def test_invalid_device_key_is_rejected(self) -> None:
        with (
            patch.object(settings, "IOT_DEVICE_API_KEY", "expected-secret"),
            patch.object(settings, "IOT_DEVICE_PLANT_ID", self.plant_id),
            self.assertRaises(HTTPException) as error,
        ):
            create_iot_sensor_reading(
                self.create_reading(),
                self.db,
                x_device_api_key="wrong-secret",
            )

        self.assertEqual(error.exception.status_code, 401)
        self.db.add.assert_not_called()

    def test_device_cannot_write_to_another_plant(self) -> None:
        with (
            patch.object(settings, "IOT_DEVICE_API_KEY", "test-device-secret"),
            patch.object(settings, "IOT_DEVICE_PLANT_ID", self.plant_id),
            self.assertRaises(HTTPException) as error,
        ):
            create_iot_sensor_reading(
                self.create_reading(uuid4()),
                self.db,
                x_device_api_key="test-device-secret",
            )

        self.assertEqual(error.exception.status_code, 403)
        self.db.add.assert_not_called()

    def test_endpoint_requires_device_configuration(self) -> None:
        with (
            patch.object(settings, "IOT_DEVICE_API_KEY", None),
            patch.object(settings, "IOT_DEVICE_PLANT_ID", self.plant_id),
            self.assertRaises(HTTPException) as error,
        ):
            create_iot_sensor_reading(
                self.create_reading(),
                self.db,
                x_device_api_key="test-device-secret",
            )

        self.assertEqual(error.exception.status_code, 503)

    def test_serial_json_line_is_saved_for_configured_plant(self) -> None:
        payload = {
            "plant_id": str(self.plant_id),
            "temperature": 23.4,
            "humidity": 62.5,
            "water_temperature": 20.8,
            "water_level": 85.0,
            "ph": 6.1,
            "tds": 720.0,
            "light": 14500.0,
        }
        db = Mock()
        service = Mock()
        service.create_device_reading.return_value = SimpleNamespace(id=7)
        reader = SerialSensorReader("COM5", 9600, self.plant_id)

        with (
            patch("app.iot.serial_ingest.SessionLocal", return_value=db),
            patch("app.iot.serial_ingest.SensorReadingService", return_value=service),
        ):
            reader._store_reading((json.dumps(payload) + "\r\n").encode())

        saved_reading = service.create_device_reading.call_args.args[0]
        self.assertEqual(saved_reading.plant_id, self.plant_id)
        self.assertEqual(saved_reading.temperature, 23.4)
        self.assertEqual(saved_reading.tds, 720.0)
        db.close.assert_called_once()

    def test_serial_reader_ignores_another_plant(self) -> None:
        payload = {
            "plant_id": str(uuid4()),
            "temperature": 23.4,
        }
        reader = SerialSensorReader("COM5", 9600, self.plant_id)

        with patch("app.iot.serial_ingest.SessionLocal") as session_factory:
            reader._store_reading(json.dumps(payload).encode())

        session_factory.assert_not_called()


if __name__ == "__main__":
    unittest.main()
