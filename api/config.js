module.exports = (req, res) => {
  res.setHeader("Content-Type", "application/javascript; charset=utf-8");
  res.setHeader("Cache-Control", "no-store");
  res.status(200).send(
    "window.CONFIG = " +
      JSON.stringify({
        channelId: process.env.THINGSPEAK_CHANNEL_ID || "",
        readKey: process.env.THINGSPEAK_READ_KEY || ""
      }) +
      ";"
  );
};
