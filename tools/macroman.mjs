// Text till Mac OS 9: Mac Roman-bytes och C-strängar. Delas av verktygen som genererar headers.

const MAC = { 'Ä': 0x80, 'Å': 0x81, 'É': 0x83, 'Ö': 0x85, 'Ü': 0x86, 'é': 0x8E, 'ä': 0x8A, 'å': 0x8C, 'ö': 0x9A, 'ü': 0x9F,
  '–': 0xD0, '—': 0xD1, '·': 0xE1, '•': 0xA5, '’': 0xD5, '…': 0xC9, '"': 0x22 };

/** text → bytes i Mac Roman (kastar för tecken som saknas, så att inget försvinner i tysthet) */
export function macRoman(s) {
  return [...s].map(ch => {
    const c = ch.codePointAt(0);
    if (c < 0x80) return c;
    if (MAC[ch] !== undefined) return MAC[ch];
    throw new Error(`tecknet ${ch} finns inte i Mac Roman-tabellen (${s})`);
  });
}

/** C-sträng i Mac Roman, med \ooo (oktalt) för allt utanför ASCII */
export const cstr = s => '"' + macRoman(s).map(b => (b >= 0x80 || b === 0x22 || b === 0x5C
  ? '\\' + b.toString(8).padStart(3, '0') : String.fromCharCode(b))).join('') + '"';

/** C-identifierare ur ett svenskt ord: å ä → a, ö → o, versaler, annat → _ */
export const cid = s => s.normalize('NFD').replace(/[̀-ͯ]/g, '').toUpperCase().replace(/[^A-Z0-9]+/g, '_');
