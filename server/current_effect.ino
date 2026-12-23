/*
 * The effect that is currently running is stored in current.dat, separately from the
 * per-effect saves in saves.dat, so that it can be restored when the tree is powered on
 *
 * File format of current.dat (identical to the message sent to the led controller):
 * Byte 0: Effect id
 * Byte 1: Effect version
 * Bytes 2..n: Parameters
 */

/* 
 * Store the current effect
 * Skips the write if nothing changed to reduce flash wear
 */
void save_current_effect(uint8_t *bytes, uint32_t n_bytes) {
  if (SPIFFS.exists(CURRENT_EFFECT_FILE)) {
    uint32_t size = 0;
    uint8_t *saved = read_content(CURRENT_EFFECT_FILE, &size);
    bool unchanged = size == n_bytes && memcmp(saved, bytes, n_bytes) == 0;

    free(saved);

    if (unchanged) {
      return;
    }
  }

  File file = SPIFFS.open(CURRENT_EFFECT_FILE, FILE_WRITE);

  write_file(&file, bytes, n_bytes);
  file.close();
}

/*
 * Command the led controller to run the stored effect, if there is one
 * Returns false if the led controller did not accept it
 */
bool restore_current_effect(void) {
  /*
   * The ESP32 prints its boot log over the same UART, which the led controller may have
   * interpreted as commands. Reset it so that it is ready for commands, even if there is
   * no effect to restore
   */
  reset();

  if (!SPIFFS.exists(CURRENT_EFFECT_FILE)) {
    return true;
  }

  uint32_t size = 0;
  uint8_t *bytes = read_content(CURRENT_EFFECT_FILE, &size);

  bool restored = false;

  for (int i = 0; i < RESTORE_EFFECT_ATTEMPTS && size >= 2 && !restored; i ++) {
    uint8_t reply[UART_RX_BUF_SIZE];
    uint32_t reply_len = 0;

    if (uart_exchange(bytes, size, reply, &reply_len)) {
      restored = reply_len == 1 && reply[0] == EFFECT_OK;
    }

    /* Don't leave the led controller waiting on the rest of an effect it did not accept */
    if (!restored) {
      reset();
    }
  }

  free(bytes);

  return restored;
}
