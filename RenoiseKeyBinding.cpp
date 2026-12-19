#include <QDebug>

#include "RenoiseKeyBinding.h"

RenoiseKeyBinding::RenoiseKeyBinding( QString iTopic, QString iBinding, QString iKey )
{
  topic = iTopic;
  binding = iBinding;
  key = iKey;
}

RenoiseKeyBinding::RenoiseKeyBinding( const QDomElement &e )
{
  topic = e.elementsByTagName("Topic").item(0).firstChild().toText().data();
  binding = e.elementsByTagName("Binding").item(0).firstChild().toText().data();
  key = e.elementsByTagName("Key").item(0).firstChild().toText().data();

  // Plain string replacement works on both Qt 5 and Qt 6 (QRegExp was
  // removed in Qt 6).  The "Alt" replacement in the original code was a
  // no-op and has been dropped.
  key.replace(" ", "");
  key.replace("Control", "Ctrl");

  //  qDebug() << "Topic =" << topic << "Binding =" << binding << "Key =" << key << endl;

  // qDebug() << key;
}

QString RenoiseKeyBinding::getID() const
{
  return topic + "-" + binding;
}
