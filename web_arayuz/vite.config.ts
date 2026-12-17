import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

export default defineConfig({
  plugins: [react()],
  server: {
    port: 5173,
    // Üretilen protokol dosyası web_arayuz'un dışında (../protokol/uretilen/ts).
    // Geliştirme sunucusunun oradan dosya okumasına izin ver.
    fs: { allow: ['..'] },
  },
});
