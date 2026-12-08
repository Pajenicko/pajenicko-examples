# Pájeníčko – příklady k produktům

Ukázkové projekty, zapojení a poznámky k produktům z e-shopu [pajenicko.cz](https://pajenicko.cz).

Produkty **prodáváme, ale nevyrábíme**. Příklady vznikají tak, že desku skutečně zapojíme a vyzkoušíme, a co zjistíme (pinout, kdy co nefunguje, nastavení nástrojů), sepíšeme sem. Nejde o oficiální dokumentaci výrobce. Kde jsme převzali informace z cizího zdroje, je to uvedeno a odkázáno.

## Produkty

| Produkt | Co v příkladu najdete |
|---|---|
| [ESP32-S3-CAM s kamerou GC2145](esp32-s3-cam-gc2145/) | pinout, MJPEG stream a snímek přes WiFi, ovládání RGB LED, zjištěná úskalí |

## Jak je to uspořádané

Každý produkt má vlastní složku s `README.md` (popis, pinout, postup) a se zdrojovými soubory příkladů:

```
nazev-produktu/
├── README.md        # pinout, nastavení, na co si dát pozor
└── nazev_prikladu/  # skeč / projekt
```

## Něco nefunguje, nebo jste našli chybu?

Založte [issue](../../issues) nebo nám napište přes [pajenicko.cz](https://pajenicko.cz). Opravy a nové příklady uvítáme jako pull request.

## Licence

Zdrojové kódy jsou pod licencí [MIT](LICENSE). Dokumentace třetích stran, na kterou odkazujeme, zůstává pod licencí svých autorů.
