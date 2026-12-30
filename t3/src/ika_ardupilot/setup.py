from setuptools import setup

paket = "ika_ardupilot"

setup(
    name=paket,
    version="0.1.0",
    packages=[paket],
    data_files=[
        ("share/ament_index/resource_index/packages", ["resource/" + paket]),
        ("share/" + paket, ["package.xml"]),
    ],
    install_requires=["setuptools"],
    zip_safe=True,
    maintainer="Minval",
    description="ArduRover -> İKA sürüş komutu köprüsü",
    license="Proprietary",
    entry_points={
        "console_scripts": [
            "ardupilot_kopru = ika_ardupilot.kopru_dugum:main",
        ],
    },
)
