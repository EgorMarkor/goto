from urllib.parse import urlencode
import argparse
import requests
import zipfile
import os
from tempfile import mkstemp

if __name__ == '__main__':
    parser = argparse.ArgumentParser()       
    parser.add_argument('--link', default=None)  
    
    args = parser.parse_args()
    
    base_url = 'https://cloud-api.yandex.net/v1/disk/public/resources/download?'
    public_key = args.link

    #print(args.download, args.unpack, type(args.download), type(args.unpack))
    
    final_url = base_url + urlencode(dict(public_key=public_key))
    response = requests.get(final_url)

    print(response.json())
    download_url = response.json()['href']
    download_response = requests.get(download_url)

    fd, path = mkstemp()

    with open(path, 'wb') as f:
        f.write(download_response.content)
        
    data_dir = os.path.dirname(__file__) + '/../data/'
    
    with zipfile.ZipFile(path, "r") as zip_ref:
        zip_ref.extractall(data_dir)
        
    os.close(fd)
        
