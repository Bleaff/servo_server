import requests
import time
import keyboard  # pip install keyboard

ESP_IP = "192.168.30.147"


def send(url):
    try:
        r = requests.get(url, timeout=1)
        print(">", url, "->", r.text)
    except Exception as e:
        print("Error:", e)

def move(servo, direction):
    send(f"http://{ESP_IP}/move?servo={servo}&dir={direction}")

def stop(servo):
    send(f"http://{ESP_IP}/stop?servo={servo}")

# Храним текущее состояние серво
servo_state = {1: None, 2: None}

print("Управление стрелками (ESC = выход)")

while True:
    if keyboard.is_pressed("esc"):
        print("Выход")
        break

    # Servo 1 ← →
    if keyboard.is_pressed("left"):
        if servo_state[1] != "left":
            move(1, "left")
            servo_state[1] = "left"
    elif keyboard.is_pressed("right"):
        if servo_state[1] != "right":
            move(1, "right")
            servo_state[1] = "right"
    else:
        if servo_state[1] is not None:
            stop(1)
            servo_state[1] = None

    # Servo 2 ↑ ↓
    if keyboard.is_pressed("up"):
        if servo_state[2] != "up":
            move(2, "up")
            servo_state[2] = "up"
    elif keyboard.is_pressed("down"):
        if servo_state[2] != "down":
            move(2, "down")
            servo_state[2] = "down"
    else:
        if servo_state[2] is not None:
            stop(2)
            servo_state[2] = None

    time.sleep(0.05)
