#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QImage>
#include <QImageReader>
#include <QFileInfo>
#include <QColor>
#include <QVector>
#include <QHash>
#include <QPair>
#include <algorithm>

const QString CHARSET =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789"
    " .,!?;:'\"-_/\\()[]{}@#$%&*+=<>";

const int CHANNEL_LEVELS[] = {0, 51, 102, 153, 204, 255};

QHash<QChar, QColor> char_to_rgb;
QHash<QRgb, QChar> rgb_to_char;


void build_colour_table()
{
    QVector<QColor> colours;

    for (int red : CHANNEL_LEVELS) {
        for (int green : CHANNEL_LEVELS) {
            for (int blue : CHANNEL_LEVELS) {
                colours.append(QColor(red, green, blue));
            }
        }
    }

    for (int i = 0; i < CHARSET.size(); i++) {
        QColor colour = colours[i];

        char_to_rgb.insert(CHARSET[i], colour);
        rgb_to_char.insert(colour.rgb(), CHARSET[i]);
    }
}


bool encode(const QString &message, const QString &output_path)
{
    if (message.isEmpty())
        throw QString("The message cannot be empty.");

    QStringList lines = message.split('\n', Qt::KeepEmptyParts);

    int width = 1;

    for (const QString &line : lines) {
        if (line.size() > 255)
            throw QString("Each line can contain a maximum of 255 characters.");

        width = qMax(width, line.size());
    }

    for (QChar character : message) {
        if (character != '\n' && !char_to_rgb.contains(character)) {
            throw QString("Unsupported character: ") + character;
        }
    }

    QImage image(width, lines.size(), QImage::Format_RGBA8888);
    image.fill(Qt::transparent);

    for (int y = 0; y < lines.size(); y++) {
        const QString &line = lines[y];

        for (int x = 0; x < line.size(); x++) {
            QColor colour = char_to_rgb.value(line[x]);
            colour.setAlpha(x + 1);

            image.setPixelColor(x, y, colour);
        }
    }

    QString path = output_path;

    if (!path.endsWith(".png", Qt::CaseInsensitive))
        path += ".png";

    if (!image.save(path, "PNG"))
        throw QString("Could not save PNG image.");

    return true;
}


QString decode(const QString &input_path)
{
    QImageReader reader(input_path);

    if (reader.format().toLower() != "png")
        throw QString("Please select a PNG image.");

    QImage image = reader.read();

    if (image.isNull())
        throw QString("Could not open image.");

    QStringList decoded_lines;

    for (int y = 0; y < image.height(); y++) {
        QVector<QPair<int, QChar>> characters;

        for (int x = 0; x < image.width(); x++) {
            QColor pixel = image.pixelColor(x, y);

            int alpha = pixel.alpha();

            if (alpha == 0)
                continue;

            QRgb rgb = qRgb(
                pixel.red(),
                pixel.green(),
                pixel.blue()
            );

            if (!rgb_to_char.contains(rgb))
                throw QString("The image contains an unknown colour.");

            characters.append(
                qMakePair(alpha, rgb_to_char.value(rgb))
            );
        }

        std::sort(
            characters.begin(),
            characters.end(),
            [](const auto &a, const auto &b) {
                return a.first < b.first;
            }
        );

        QString line;

        for (int i = 0; i < characters.size(); i++) {
            if (characters[i].first != i + 1)
                throw QString("The image is damaged or contains missing positions.");

            line += characters[i].second;
        }

        decoded_lines.append(line);
    }

    return decoded_lines.join('\n');
}


int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    build_colour_table();

    QWidget window;
    window.setWindowTitle("Chromacode");
    window.setFixedSize(460, 390);

    QVBoxLayout *layout = new QVBoxLayout(&window);

    QLabel *input_label = new QLabel("Message to encode:");
    QPlainTextEdit *message_input = new QPlainTextEdit();

    QPushButton *encode_button =
        new QPushButton("Encode and save PNG");

    QLabel *decode_label = new QLabel("Decode an image:");

    QPushButton *decode_button =
        new QPushButton("Open PNG image");

    QLabel *output_label = new QLabel("Decoded message:");

    QPlainTextEdit *decoded_output = new QPlainTextEdit();
    decoded_output->setReadOnly(true);

    layout->addWidget(input_label);
    layout->addWidget(message_input);
    layout->addWidget(encode_button);
    layout->addWidget(decode_label);
    layout->addWidget(decode_button);
    layout->addWidget(output_label);
    layout->addWidget(decoded_output);

    QObject::connect(encode_button, &QPushButton::clicked, [&]() {
        QString message = message_input->toPlainText();

        QString filename = QFileDialog::getSaveFileName(
            &window,
            "Save Chromacode image",
            "chromacode.png",
            "PNG image (*.png)"
        );

        if (filename.isEmpty())
            return;

        try {
            encode(message, filename);

            QMessageBox::information(
                &window,
                "Chromacode",
                "Image saved successfully."
            );
        }
        catch (const QString &error) {
            QMessageBox::critical(
                &window,
                "Chromacode",
                error
            );
        }
    });

    QObject::connect(decode_button, &QPushButton::clicked, [&]() {
        QString filename = QFileDialog::getOpenFileName(
            &window,
            "Open Chromacode image",
            "",
            "PNG image (*.png)"
        );

        if (filename.isEmpty())
            return;

        try {
            QString message = decode(filename);

            decoded_output->setPlainText(message);
        }
        catch (const QString &error) {
            QMessageBox::critical(
                &window,
                "Chromacode",
                error
            );
        }
    });

    window.show();

    return app.exec();
}

