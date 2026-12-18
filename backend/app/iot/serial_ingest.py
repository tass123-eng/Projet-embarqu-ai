import logging
import threading
from uuid import UUID

import serial
from fastapi import HTTPException
from pydantic import ValidationError
from sqlalchemy.exc import SQLAlchemyError

from app.core.database import SessionLocal
from app.schemas.sensor_readingsSchema import SensorReadingCreate
from app.services.sensor_readingsService import SensorReadingService

logger = logging.getLogger(__name__)


class SerialSensorReader:
    def __init__(self, port: str, baud_rate: int, plant_id: UUID):
        self.port = port
        self.baud_rate = baud_rate
        self.plant_id = plant_id
        self._stop_event = threading.Event()
        self._serial: serial.Serial | None = None
        self._thread: threading.Thread | None = None

    def start(self) -> None:
        self._serial = serial.Serial(self.port, self.baud_rate, timeout=1)
        self._thread = threading.Thread(
            target=self._read_lines,
            name="sensor-serial-reader",
            daemon=True,
        )
        self._thread.start()
        logger.info("Reading sensor JSON from %s at %s baud", self.port, self.baud_rate)

    def stop(self) -> None:
        self._stop_event.set()
        if self._thread is not None:
            self._thread.join(timeout=2)
            if self._thread.is_alive():
                logger.warning("Serial sensor reader did not stop within two seconds")
        if self._serial is not None:
            self._serial.close()

    def _read_lines(self) -> None:
        if self._serial is None:
            raise RuntimeError("Serial port has not been opened")

        try:
            while not self._stop_event.is_set():
                line = self._serial.readline()
                if line.strip():
                    self._store_reading(line)
        except serial.SerialException:
            if not self._stop_event.is_set():
                logger.exception("Serial sensor reader stopped unexpectedly")

    def _store_reading(self, line: bytes) -> None:
        try:
            reading = SensorReadingCreate.model_validate_json(line)
        except (ValidationError, ValueError):
            logger.warning("Ignoring malformed sensor JSON received over serial")
            return

        if reading.plant_id != self.plant_id:
            logger.warning("Ignoring serial reading for an unauthorized plant")
            return

        db = SessionLocal()
        try:
            saved_reading = SensorReadingService(db).create_device_reading(reading)
        except HTTPException as error:
            logger.warning("Serial sensor reading was not saved: %s", error.detail)
        except SQLAlchemyError:
            logger.exception("Database error while saving serial sensor reading")
        else:
            logger.info("Saved serial sensor reading %s", saved_reading.id)
        finally:
            db.close()
