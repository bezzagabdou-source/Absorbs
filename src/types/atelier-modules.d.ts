/**
 * تصريحات وحدات بدون أنواع (ATELIER).
 * نضيف فقط ما نستخدمه فعليًا — لا any عامة في منطق التطبيق.
 */
declare module "seek-bzip" {
  const bunzip: {
    decode(input: Uint8Array | Buffer, multistream?: boolean): Uint8Array;
  };
  export default bunzip;
}

declare module "lzma-purejs" {
  const lzma: {
    decompress(input: Uint8Array): Uint8Array;
    decompressFile(input: Uint8Array): Uint8Array;
    compress(input: Uint8Array): Uint8Array;
  };
  export default lzma;
}
