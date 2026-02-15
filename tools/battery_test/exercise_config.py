"""Maximum power draw exercise configuration for battery drain testing."""

MAX_POWER_EXERCISE = {
    "name": "Battery Drain Test",
    "countdown_sec": 0,
    "segments": [{
        "max_duration_ms": 60000,  # 1 minute per exercise cycle
        "audio": {
            "gain": 1.0,
            "frequency": {
                "inputs": [{"axis": "pitch"}],
                "base_hz": 400,
                "max_hz": 1200,
                "hz_per_deg": 80
            },
            "stereo_balance": {
                "inputs": [{"axis": "roll"}],
                "full_pan_deg": 15
            },
            "amplitude": {
                "inputs": [{"axis": "pitch"}, {"axis": "roll"}],
                "saturation_deg": 10
            }
        },
        "haptic": {
            "mode": "linear",
            "input": "roll",
            "saturation_deg": 15.0,
            "max_intensity": 1.0
        },
        "streaming": {
            "orientation": {"live": True, "record": False},
            "home": {"live": False, "record": False},
            "deadzone": {"live": False, "record": False}
        }
    }]
}

# Minimal keep-alive exercise to prevent device sleep (silent, 1 second)
KEEPALIVE_EXERCISE = {
    "name": "KeepAlive",
    "countdown_sec": 0,
    "segments": [{
        "max_duration_ms": 1000,  # 1 second
        "streaming": {
            "orientation": {"live": False, "record": False},
            "home": {"live": False, "record": False},
            "deadzone": {"live": False, "record": False}
        }
    }]
}


def get_exercise_config(duration_sec: int = 60) -> dict:
    """Get exercise config with custom duration.

    Args:
        duration_sec: Exercise duration in seconds (default 60)

    Returns:
        Exercise configuration dictionary
    """
    config = MAX_POWER_EXERCISE.copy()
    config["segments"] = [seg.copy() for seg in MAX_POWER_EXERCISE["segments"]]
    config["segments"][0]["max_duration_ms"] = duration_sec * 1000
    return config


def get_keepalive_config() -> dict:
    """Get minimal keep-alive exercise config.

    Returns:
        Keep-alive exercise configuration dictionary
    """
    return KEEPALIVE_EXERCISE.copy()
