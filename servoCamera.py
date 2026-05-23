import socket
import struct
import cv2
import numpy as np
import time
import requests
import threading
from pynput import keyboard  # pip install pynput

# ==== SETTINGS ====
ESP32_CAM_IP = "192.168.30.237"    # ESP32-CAM API
ESP32_SERVO_IP = "192.168.30.147"  # ESP32 for servos
TCP_HOST = "0.0.0.0"
TCP_PORT = 53765

# ==== GLOBAL STATE ====
stop_flag = False
servo_state = {1: None, 2: None}
ESP32_API = f"http://{ESP32_CAM_IP}"
frame_buffer = None
lock = threading.Lock()


# ==== API HELPERS ====
def send(url):
    try:
        r = requests.get(url, timeout=1)
        print(">", url, "->", r.text)
    except Exception as e:
        print("Error:", e)

def move(servo, direction):
    send(f"http://{ESP32_SERVO_IP}/move?servo={servo}&dir={direction}")

def stop_servo(servo):
    send(f"http://{ESP32_SERVO_IP}/stop?servo={servo}")

def set_stream_target(ip: str, port: int):
    try:
        url = f"{ESP32_API}/set?ip={ip}&port={port}"
        r = requests.get(url, timeout=2)
        if r.status_code == 200:
            print(f"[CAMERA CONFIG] Stream target set to {ip}:{port}")
        else:
            print(f"[CAMERA CONFIG] Failed: {r.status_code}")
    except Exception as e:
        print("[CAMERA CONFIG ERROR]", e)


# ==== CAMERA STATUS POLLING ====
def poll_status():
    while not stop_flag:
        try:
            r = requests.get(f"{ESP32_API}/status", timeout=2)
            if r.status_code == 200:
                print("[API STATUS]", r.json())
        except Exception as e:
            print("[API ERROR]", e)
        time.sleep(5)


# ==== STREAM READER (background) ====
def stream_receiver():
    global stop_flag, frame_buffer
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind((TCP_HOST, TCP_PORT))
        s.listen(1)
        print(f"[STREAM] Listening on {TCP_HOST}:{TCP_PORT}")
        conn, addr = s.accept()
        print("[STREAM] Connected from:", addr)

        with conn:
            frame_count = 0
            start_time = time.time()
            total_bytes = 0
            fps = 0

            while not stop_flag:
                size_data = conn.recv(4)
                if not size_data:
                    break
                frame_size = struct.unpack("<I", size_data)[0]

                buf = b""
                while len(buf) < frame_size:
                    data = conn.recv(frame_size - len(buf))
                    if not data:
                        break
                    buf += data

                if len(buf) != frame_size:
                    print("[STREAM] Incomplete frame")
                    continue

                jpg = np.frombuffer(buf, dtype=np.uint8)
                frame = cv2.imdecode(jpg, cv2.IMREAD_COLOR)
                if frame is None:
                    print("[STREAM] Decode failed")
                    continue

                # compute fps
                frame_count += 1
                total_bytes += len(buf)
                elapsed = time.time() - start_time
                if elapsed >= 1.0:
                    fps = frame_count / elapsed
                    bitrate_kbps = (total_bytes * 8 / 1000) / elapsed
                    print(f"[STREAM] FPS={fps:.1f}, bitrate={bitrate_kbps:.1f} kbps, frame={len(buf)/1024:.1f} KB")
                    frame_count = 0
                    total_bytes = 0
                    start_time = time.time()

                # store frame for main thread
                with lock:
                    frame_buffer = (frame.copy(), fps)


# ==== KEYBOARD CONTROL ====
def keyboard_control():
    global stop_flag, servo_state

    def on_press(key):
        try:
            if key == keyboard.Key.esc:
                print("Exit by ESC")
                stop_servo(1)
                stop_servo(2)
                stop_flag = True
                return False

            elif key == keyboard.Key.up:
                if servo_state[2] != "up":
                    move(2, "up")
                    servo_state[2] = "up"
            elif key == keyboard.Key.down:
                if servo_state[2] != "down":
                    move(2, "down")
                    servo_state[2] = "down"
            elif key == keyboard.Key.left:
                if servo_state[1] != "left":
                    move(1, "left")
                    servo_state[1] = "left"
            elif key == keyboard.Key.right:
                if servo_state[1] != "right":
                    move(1, "right")
                    servo_state[1] = "right"
            elif hasattr(key, 'char') and key.char == 't':
                new_ip = input("Enter new server IP: ").strip()
                new_port = input("Enter port (default 53765): ").strip() or "53765"
                set_stream_target(new_ip, int(new_port))
        except AttributeError:
            pass

    def on_release(key):
        if key in (keyboard.Key.left, keyboard.Key.right):
            if servo_state[1] is not None:
                stop_servo(1)
                servo_state[1] = None
        elif key in (keyboard.Key.up, keyboard.Key.down):
            if servo_state[2] is not None:
                stop_servo(2)
                servo_state[2] = None

    with keyboard.Listener(on_press=on_press, on_release=on_release) as listener:
        listener.join()


# ==== MAIN ====
if __name__ == "__main__":
    print("Controls: Arrows = move servos | T = set stream target | ESC = exit")

    # background threads
    threading.Thread(target=stream_receiver, daemon=True).start()
    threading.Thread(target=keyboard_control, daemon=True).start()

    # OpenCV display (MAIN THREAD ONLY)
    while not stop_flag:
        with lock:
            if frame_buffer is not None:
                frame, fps = frame_buffer
            else:
                frame = None
        if frame is not None:
            cv2.putText(frame, f"FPS: {fps:.1f}", (10, 30),
                        cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)
            cv2.imshow("ESP32-CAM Stream", frame)
        if cv2.waitKey(1) & 0xFF == 27:  # ESC from OpenCV window
            stop_flag = True
            break

    cv2.destroyAllWindows()
    print("Stopped.")
