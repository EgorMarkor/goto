from setuptools import find_namespace_packages, setup

requirements = [] # deprecated

setup(
    name="cheb_EN",
    version="1.5",
    install_requires=requirements,
    packages=find_namespace_packages(include=["cheb_EN*"]),
)
