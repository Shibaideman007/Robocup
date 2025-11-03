# OpenMV Color and Letter Detection
import sensor, image, time, pyb

# Color Thresholds (adjust for your lighting)
red_threshold = (30, 100, 15, 127, 15, 127)
yellow_threshold = (50, 100, -20, 20, 30, 127)
green_threshold = (30, 100, -64, -8, -32, 32)

# Letter Detection Settings
letter_min_size = 2000
letter_max_size = 10000

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)
sensor.skip_frames(time = 2000)
clock = time.clock()

uart = pyb.UART(3, 9600) # Connect to Arduino

def send_victim_data(victim_type):
    uart.writechar(ord(victim_type))

while(True):
    img = sensor.snapshot()

    # Detect colored victims
    for blob in img.find_blobs([red_threshold, yellow_threshold, green_threshold],
                             pixels_threshold=100, area_threshold=100, merge=True):
        if blob.code() == 1: # Red
            send_victim_data('R')
        elif blob.code() == 2: # Yellow
            send_victim_data('Y')
        elif blob.code() == 4: # Green
            send_victim_data('G')

    # Detect letter victims (H/S/U)
    img.binary([(0, 64)]) # Black letters on white
    for blob in img.find_blobs([(0, 64)], pixels_threshold=50, area_threshold=50):
        img.draw_rectangle(blob.rect())
        roi = (blob.x(), blob.y(), blob.w(), blob.h())
        img = img.to_grayscale().binary([(0, 64)])
        for l in img.find_letter(roi=roi):
            if l.letter() == 'H':
                send_victim_data('H')
            elif l.letter() == 'S':
                send_victim_data('S')
            elif l.letter() == 'U':
                send_victim_data('U')
