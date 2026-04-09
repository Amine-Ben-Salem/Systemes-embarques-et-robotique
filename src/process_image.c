#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>
#include <leds.h>
#include "process_image.h"
#include "main.h"

#define DEBUG 1

static float    distance_cm   = 0;
static uint16_t line_position = IMAGE_BUFFER_SIZE / 2;
static color_detection_t detect_color = RED_COLOR;

static BSEMAPHORE_DECL(image_ready_sem, TRUE);

/*
 * Cherche une ligne sombre dans le buffer.
 * Retourne la largeur en pixels, 0 si non trouvée.
 * Met à jour line_position si une ligne valide est trouvée.
 */
uint16_t extract_line_width(uint8_t *buffer) {

    // Calcul de la moyenne pour seuiller
    uint32_t mean = 0;
    for (uint16_t i = 0; i < IMAGE_BUFFER_SIZE; i++)
        mean += buffer[i];
    mean /= IMAGE_BUFFER_SIZE;

    uint16_t i = 0;

    while (i < IMAGE_BUFFER_SIZE - WIDTH_SLOPE) {

        // Cherche un front descendant (début de la ligne sombre)
        if (buffer[i] > mean && buffer[i + WIDTH_SLOPE] < mean) {
            uint16_t begin = i;
            i += WIDTH_SLOPE;

            // Cherche un front montant (fin de la ligne sombre)
            while (i < IMAGE_BUFFER_SIZE) {
                if (buffer[i] > mean && buffer[i - WIDTH_SLOPE] < mean) {
                    uint16_t end   = i;
                    uint16_t width = end - begin;

                    if (width < MIN_LINE_WIDTH) {
                        // Ligne trop petite → on reprend la recherche depuis end
                        #if DEBUG
                        chprintf((BaseSequentialStream *)&SDU1, "Line too small (%d px), continuing\n", width);
                        #endif
                        break; // sort du while intérieur, continue le while extérieur
                    }

                    // Ligne valide
                    line_position = (begin + end) / 2;
                    #if DEBUG
                    chprintf((BaseSequentialStream *)&SDU1,
                             "Line found: begin=%d end=%d width=%d pos=%d\n",
                             begin, end, width, line_position);
                    #endif

                    // Plafonnement à la distance maximale
                    if ((PXTOCM / width) > MAX_DISTANCE)
                        return PXTOCM / MAX_DISTANCE;
                    return width;
                }
                i++;
            }
            // Pas de fin trouvée ou ligne trop petite → continue
        }
        i++;
    }

    #if DEBUG
    chprintf((BaseSequentialStream *)&SDU1, "Line not found\n");
    #endif
    return 0;
}

/* ── Thread capture ── */
static THD_WORKING_AREA(waCaptureImage, 256);
static THD_FUNCTION(CaptureImage, arg) {
    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    po8030_advanced_config(FORMAT_RGB565, 0, USED_LINE, IMAGE_BUFFER_SIZE, 2,
                           SUBSAMPLING_X1, SUBSAMPLING_X1);
    dcmi_enable_double_buffering();
    dcmi_set_capture_mode(CAPTURE_ONE_SHOT);
    dcmi_prepare();

    while (1) {
        dcmi_capture_start();
        wait_image_ready();
        chBSemSignal(&image_ready_sem);
    }
}

/* ── Thread traitement ── */
static THD_WORKING_AREA(waProcessImage, 1024);
static THD_FUNCTION(ProcessImage, arg) {
    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    uint8_t  image[IMAGE_BUFFER_SIZE] = {0};
    bool     send_to_computer = true;

    while (1) {
        chBSemWait(&image_ready_sem);

        uint8_t *ptr = dcmi_get_last_image_ptr();

        // Extraction du canal couleur (RGB565 → 1 octet par pixel)
        switch (detect_color) {
            case RED_COLOR:
                toggle_rgb_led(USED_RGB_LED, RED_LED, INTENSITY_RGB_LED);
                for (uint16_t i = 0; i < IMAGE_BUFFER_SIZE; i++)
                    image[i] = ptr[2*i] & 0xF8;          // 5 MSbits du 1er octet
                break;
            case GREEN_COLOR:
                toggle_rgb_led(USED_RGB_LED, GREEN_LED, INTENSITY_RGB_LED);
                for (uint16_t i = 0; i < IMAGE_BUFFER_SIZE; i++)
                    image[i] = ((ptr[2*i]   & 0x07) << 5) |
                               ((ptr[2*i+1] & 0xE0) >> 3);
                break;
            case BLUE_COLOR:
                toggle_rgb_led(USED_RGB_LED, BLUE_LED, INTENSITY_RGB_LED);
                for (uint16_t i = 0; i < IMAGE_BUFFER_SIZE; i++)
                    image[i] = (ptr[2*i+1] & 0x1F) << 3; // 5 LSbits du 2e octet
                break;
        }

        uint16_t width = extract_line_width(image);
        distance_cm = (width > 0) ? (PXTOCM / width) : 0.0f;

        if (send_to_computer)
            SendUint8ToComputer(image, IMAGE_BUFFER_SIZE);
        send_to_computer = !send_to_computer;
    }
}

/* ── Accesseurs ── */
float    get_distance_cm(void)   { return distance_cm; }
bool     get_line_found(void)    { return distance_cm > 0.0f; }
uint16_t get_line_position(void) { return line_position; }

void process_image_start(void) {
    chThdCreateStatic(waProcessImage, sizeof(waProcessImage), NORMALPRIO, ProcessImage, NULL);
    chThdCreateStatic(waCaptureImage, sizeof(waCaptureImage), NORMALPRIO, CaptureImage, NULL);
}

void select_color_detection(color_detection_t color) {
    set_rgb_led(USED_RGB_LED, 0, 0, 0);
    detect_color = color;
}