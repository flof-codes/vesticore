# Install dependency

cd tools/battery_test
pip install -r requirements.txt

# Test 1: Charging (start with low battery, connect charger)

python test_charging.py --poll-interval 30

# Test 2: Discharge (start with full battery)

python test_discharge.py --exercise-duration 60 --poll-interval 10

# Test 3: Standby (start at ~50% battery)

python test_standby.py --cycles 3 --sleep-hours 1

# Test 4: Active Standby (connected but idle)

python test_active_standby.py --duration 15 --poll-interval 30
